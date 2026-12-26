"""Cordon tree-walking interpreter for the scalar subset (Phase B).

Executes fn declarations. AI declarations are NOT executed here:
`run` on a program whose entry involves train/evaluate/improve raises
NotYetImplementedPhase with the roadmap phase named — by design.
"""
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from . import ast_nodes as A
from .diagnostics import CordonRuntimeError, NotYetImplementedPhase
from runtime.tensor import Tensor


class _Return(Exception):
    def __init__(self, value):
        self.value = value


class _Break(Exception):
    pass


class _Continue(Exception):
    pass


class Interpreter:
    def __init__(self, program, filename="<input>", out=None):
        self.program = program
        self.filename = filename
        self.functions = {d.name: d for d in program.decls if isinstance(d, A.FnDecl)}
        self.out = out if out is not None else print

    def run_main(self):
        if "main" not in self.functions:
            raise CordonRuntimeError("no fn main() to run", 1, 1, self.filename)
        return self._call("main", [])

    def _call(self, name, args):
        if name == "print":
            self.out(" ".join(self._fmt(a) for a in args))
            return None
        if name == "len":
            return len(args[0])
        if name == "abs":
            return abs(args[0])
        if name == "sqrt":
            return math.sqrt(args[0])
        # Phase C tensor builtins — thin, honest wrappers over runtime.tensor
        if name == "tensor":
            return Tensor(args[0])
        if name == "matmul":
            return args[0].matmul(args[1])
        if name == "relu":
            return args[0].relu()
        if name == "tsum":
            return args[0].sum().to_nested()
        if name == "tmean":
            return args[0].mean().to_nested()
        if name == "shape":
            return list(args[0].shape)
        if name == "tdata":
            return args[0].to_nested()
        fn = self.functions.get(name)
        if fn is None:
            raise CordonRuntimeError(f"call to undefined function '{name}'", 1, 1, self.filename)
        env = {}
        for (pname, _), value in zip(fn.params, args):
            env[pname] = value
        try:
            self._exec_block(fn.body, env)
        except _Return as ret:
            return ret.value
        return None

    @staticmethod
    def _fmt(value):
        if isinstance(value, Tensor):
            return repr(value)
        if isinstance(value, bool):
            return "true" if value else "false"
        if isinstance(value, float) and value == int(value) and abs(value) < 1e15:
            return str(value)
        return str(value)

    def _exec_block(self, stmts, env):
        for stmt in stmts:
            self._exec_stmt(stmt, env)

    def _exec_stmt(self, stmt, env):
        if isinstance(stmt, A.LetStmt):
            env[stmt.name] = self._eval(stmt.value, env)
        elif isinstance(stmt, A.AssignStmt):
            if stmt.name not in env:
                raise CordonRuntimeError(f"assignment to undefined variable '{stmt.name}'",
                                         stmt.line, stmt.col, self.filename)
            env[stmt.name] = self._eval(stmt.value, env)
        elif isinstance(stmt, A.ExprStmt):
            self._eval(stmt.expr, env)
        elif isinstance(stmt, A.ReturnStmt):
            raise _Return(self._eval(stmt.value, env) if stmt.value is not None else None)
        elif isinstance(stmt, A.IfStmt):
            branch = stmt.then_block if self._eval(stmt.cond, env) else stmt.else_block
            self._exec_block(branch, env)
        elif isinstance(stmt, A.WhileStmt):
            while self._eval(stmt.cond, env):
                try:
                    self._exec_block(stmt.body, env)
                except _Break:
                    break
                except _Continue:
                    continue
        elif isinstance(stmt, A.BreakStmt):
            raise _Break()
        elif isinstance(stmt, A.ContinueStmt):
            raise _Continue()
        else:
            raise CordonRuntimeError(f"cannot execute statement {type(stmt).__name__}",
                                     getattr(stmt, "line", 1), getattr(stmt, "col", 1),
                                     self.filename)

    def _eval(self, expr, env):
        if isinstance(expr, A.IntLit):
            return expr.value
        if isinstance(expr, A.FloatLit):
            return expr.value
        if isinstance(expr, A.StringLit):
            return expr.value
        if isinstance(expr, A.BoolLit):
            return expr.value
        if isinstance(expr, A.Ident):
            if expr.name in env:
                return env[expr.name]
            raise CordonRuntimeError(f"undefined name '{expr.name}'",
                                     expr.line, expr.col, self.filename)
        if isinstance(expr, A.Binary):
            if expr.op == "&&":
                return bool(self._eval(expr.left, env)) and bool(self._eval(expr.right, env))
            if expr.op == "||":
                return bool(self._eval(expr.left, env)) or bool(self._eval(expr.right, env))
            left = self._eval(expr.left, env)
            right = self._eval(expr.right, env)
            if isinstance(left, Tensor) or isinstance(right, Tensor):
                ops = {"+": lambda a, b: a + b, "-": lambda a, b: a - b,
                       "*": lambda a, b: a * b, "/": lambda a, b: a / b}
                if expr.op not in ops:
                    raise CordonRuntimeError(
                        f"operator '{expr.op}' is not defined for tensors in v0.2",
                        expr.line, expr.col, self.filename)
                return ops[expr.op](left, right)
            return self._binary(expr.op, left, right, expr)
        if isinstance(expr, A.Unary):
            value = self._eval(expr.operand, env)
            if expr.op == "-":
                return -value
            if expr.op == "!":
                return not value
        if isinstance(expr, A.Call):
            if not isinstance(expr.callee, A.Ident):
                raise CordonRuntimeError("only direct function calls are supported in v0.1",
                                         expr.line, expr.col, self.filename)
            args = [self._eval(a, env) for a in expr.args]
            return self._call(expr.callee.name, args)
        if isinstance(expr, A.ArrayLit):
            return [self._eval(el, env) for el in expr.elements]
        if isinstance(expr, A.Index):
            target = self._eval(expr.target, env)
            return target[self._eval(expr.index, env)]
        raise CordonRuntimeError(f"cannot evaluate {type(expr).__name__}",
                                 getattr(expr, "line", 1), getattr(expr, "col", 1),
                                 self.filename)

    def _binary(self, op, left, right, node):
        try:
            if op == "+":
                return left + right
            if op == "-":
                return left - right
            if op == "*":
                return left * right
            if op == "/":
                if isinstance(left, int) and isinstance(right, int):
                    return left // right if (left % right == 0) else left / right
                return left / right
            if op == "%":
                return left % right
            if op == "==":
                return left == right
            if op == "!=":
                return left != right
            if op == "<":
                return left < right
            if op == "<=":
                return left <= right
            if op == ">":
                return left > right
            if op == ">=":
                return left >= right
        except ZeroDivisionError:
            raise CordonRuntimeError("division by zero", node.line, node.col, self.filename)
        raise CordonRuntimeError(f"unsupported operator '{op}'", node.line, node.col, self.filename)


def ensure_no_phase_blocked_execution(program, filename="<input>"):
    """`cordon run` executes fn main only. If the program declares training
    work, say plainly that executing it belongs to a later phase."""
    kinds = [d.kind for d in program.decls if isinstance(d, A.AIDecl)]
    later = [k for k in kinds if k in ("train", "improve")]
    if later:
        raise NotYetImplementedPhase(
            f"'{later[0]}' declarations are checked but not executed by the Phase B "
            f"toolchain: native training execution arrives in Phase D (tiny LLM) "
            f"per docs/ROADMAP.md. Nothing was trained or faked.",
            1, 1, filename)
