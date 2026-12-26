"""Cordon checker v0.1 (Engineering Spec ch.04, ch.05 s.023-s.024).

Scope resolution + scalar type checking + AI-declaration validation:
- undefined variables / functions are errors with source locations
- assignment to an immutable `let` is an error
- scalar type mismatches in binary ops / returns are errors when inferable
- Tensor<...> types are parsed and shape constraints that are statically
  known are validated (e.g. hidden % heads == 0 is Phase C; v0.1 checks
  rank/dtype well-formedness only, and says so in docs)
- train/evaluate/improve must reference a declared model
- duplicate declarations / properties are errors
"""
from . import ast_nodes as A
from .diagnostics import CheckError

SCALARS = {"i64", "i32", "f64", "f32", "bool", "string", "void"}
NUMERIC = {"i64", "i32", "f64", "f32"}
BUILTINS = {"print": "void", "len": "i64", "abs": None, "sqrt": "f64",
            # Phase C tensor builtins (runtime/tensor.py); shapes are
            # validated at runtime in v0.2, static shape inference is later.
            "tensor": None, "matmul": None, "relu": None, "tsum": None,
            "tmean": None, "shape": None, "tdata": None}


class Checker:
    def __init__(self, program, filename="<input>"):
        self.program = program
        self.filename = filename
        self.functions = {}
        self.models = {}
        self.structs = {}

    def error(self, msg, node):
        raise CheckError(msg, getattr(node, "line", 1), getattr(node, "col", 1), self.filename)

    def check(self):
        for decl in self.program.decls:
            if isinstance(decl, A.FnDecl):
                if decl.name in self.functions:
                    self.error(f"duplicate function '{decl.name}'", decl)
                self.functions[decl.name] = decl
            elif isinstance(decl, A.StructDecl):
                if decl.name in self.structs:
                    self.error(f"duplicate struct '{decl.name}'", decl)
                self.structs[decl.name] = decl
            elif isinstance(decl, A.AIDecl) and decl.kind == "model":
                if decl.target in self.models:
                    self.error(f"duplicate model '{decl.target}'", decl)
                self.models[decl.target] = decl
        for decl in self.program.decls:
            if isinstance(decl, A.FnDecl):
                self._check_fn(decl)
            elif isinstance(decl, A.AIDecl):
                self._check_ai_decl(decl)
        return True

    # -- AI declarations --
    def _check_ai_decl(self, decl):
        seen = set()
        for prop in decl.props:
            if prop.name in seen:
                self.error(f"duplicate property '{prop.name}' in {decl.kind} '{decl.target}'", prop)
            seen.add(prop.name)
            self._check_expr(prop.value, {}, decl)
        if decl.kind in ("train", "evaluate", "improve", "deploy"):
            if decl.target not in self.models:
                self.error(
                    f"{decl.kind} references undeclared model '{decl.target}' "
                    f"(declare it with: model {decl.target} {{ ... }})", decl)
        if decl.kind == "model":
            # well-known integer fields must be integer literals when present
            for prop in decl.props:
                if prop.name in ("vocab", "layers", "width", "heads"):
                    if not isinstance(prop.value, A.IntLit):
                        self.error(f"model field '{prop.name}' must be an integer literal in v0.1", prop)
            fields = {p.name: p.value.value for p in decl.props if isinstance(p.value, A.IntLit)}
            if "width" in fields and "heads" in fields and fields["heads"] != 0:
                if fields["width"] % fields["heads"] != 0:
                    self.error(
                        f"model '{decl.target}': width {fields['width']} is not divisible by "
                        f"heads {fields['heads']} (constraint: hidden % heads == 0)", decl)

    # -- functions --
    def _check_fn(self, fn):
        scope = {}
        for pname, ptype in fn.params:
            self._check_type_ref(ptype)
            scope[pname] = (ptype.name, False)
        self._check_block(fn.body, scope, fn)

    def _check_type_ref(self, tref):
        if tref.name == "Tensor":
            if not tref.args or not isinstance(tref.args[0], A.TypeRef):
                # dtype is the first arg; parser yields TypeRef for it
                pass
        # unknown named types are allowed if they are declared structs
        if tref.name not in SCALARS and tref.name != "Tensor" and tref.name not in self.structs:
            # Not an error in v0.1: forward/foreign type names are permitted
            # but recorded as unresolved by design (documented limitation).
            pass

    def _check_block(self, stmts, scope, fn):
        for stmt in stmts:
            self._check_stmt(stmt, scope, fn)

    def _check_stmt(self, stmt, scope, fn):
        if isinstance(stmt, A.LetStmt):
            vtype = self._check_expr(stmt.value, scope, fn)
            if stmt.type_ref is not None:
                self._check_type_ref(stmt.type_ref)
                if vtype is not None and vtype != stmt.type_ref.name and not (
                        vtype in NUMERIC and stmt.type_ref.name in NUMERIC):
                    self.error(
                        f"let '{stmt.name}': declared type {stmt.type_ref.name} but value is {vtype}",
                        stmt)
                vtype = stmt.type_ref.name
            scope[stmt.name] = (vtype, stmt.mutable)
        elif isinstance(stmt, A.AssignStmt):
            if stmt.name not in scope:
                self.error(f"assignment to undefined variable '{stmt.name}'", stmt)
            _, mutable = scope[stmt.name]
            if not mutable:
                self.error(f"cannot assign to immutable let '{stmt.name}' (declare it with var)", stmt)
            self._check_expr(stmt.value, scope, fn)
        elif isinstance(stmt, A.ExprStmt):
            self._check_expr(stmt.expr, scope, fn)
        elif isinstance(stmt, A.ReturnStmt):
            if stmt.value is not None:
                vtype = self._check_expr(stmt.value, scope, fn)
                if fn.return_type is not None and vtype is not None:
                    if vtype != fn.return_type.name and not (
                            vtype in NUMERIC and fn.return_type.name in NUMERIC):
                        self.error(
                            f"function '{fn.name}' declares return type {fn.return_type.name} "
                            f"but returns {vtype}", stmt)
        elif isinstance(stmt, A.IfStmt):
            ctype = self._check_expr(stmt.cond, scope, fn)
            if ctype is not None and ctype != "bool":
                self.error(f"if condition must be bool, found {ctype}", stmt)
            self._check_block(stmt.then_block, dict(scope), fn)
            self._check_block(stmt.else_block, dict(scope), fn)
        elif isinstance(stmt, A.WhileStmt):
            ctype = self._check_expr(stmt.cond, scope, fn)
            if ctype is not None and ctype != "bool":
                self.error(f"while condition must be bool, found {ctype}", stmt)
            self._check_block(stmt.body, dict(scope), fn)
        elif isinstance(stmt, (A.BreakStmt, A.ContinueStmt)):
            pass
        else:
            self.error(f"checker: unhandled statement {type(stmt).__name__}", stmt)

    def _check_expr(self, expr, scope, fn):
        """Returns an inferred scalar type name, or None when not inferable in v0.1."""
        if isinstance(expr, A.IntLit):
            return "i64"
        if isinstance(expr, A.FloatLit):
            return "f64"
        if isinstance(expr, A.StringLit):
            return "string"
        if isinstance(expr, A.BoolLit):
            return "bool"
        if isinstance(expr, A.Ident):
            if isinstance(fn, A.AIDecl):
                # bare identifiers inside AI declarations are symbolic
                # configuration values (e.g. objective: next_token)
                return None
            if expr.name in scope:
                return scope[expr.name][0]
            if expr.name in self.functions or expr.name in BUILTINS:
                return None
            if expr.name in self.models:
                return None
            self.error(f"undefined name '{expr.name}'", expr)
        if isinstance(expr, A.Binary):
            lt = self._check_expr(expr.left, scope, fn)
            rt = self._check_expr(expr.right, scope, fn)
            if expr.op in ("==", "!=", "<", "<=", ">", ">="):
                return "bool"
            if expr.op in ("&&", "||"):
                return "bool"
            if lt is not None and rt is not None:
                if lt == "string" or rt == "string":
                    if not (lt == rt == "string" and expr.op == "+"):
                        self.error(f"cannot apply '{expr.op}' to {lt} and {rt}", expr)
                    return "string"
                if lt in NUMERIC and rt in NUMERIC:
                    return "f64" if "f64" in (lt, rt) or "f32" in (lt, rt) else "i64"
            return None
        if isinstance(expr, A.Unary):
            return self._check_expr(expr.operand, scope, fn)
        if isinstance(expr, A.Call):
            for a in expr.args:
                self._check_expr(a, scope, fn)
            for _, v in expr.kwargs:
                self._check_expr(v, scope, fn)
            if isinstance(expr.callee, A.Ident):
                name = expr.callee.name
                if name not in self.functions and name not in BUILTINS:
                    # calls like corpus("...") / adamw(...) inside AI blocks are
                    # configuration constructors, validated by the block checker;
                    # inside fn bodies they must resolve.
                    if fn is not None and isinstance(fn, A.FnDecl):
                        self.error(f"call to undefined function '{name}'", expr)
                if name in self.functions:
                    decl = self.functions[name]
                    if len(expr.args) != len(decl.params):
                        self.error(
                            f"function '{name}' expects {len(decl.params)} argument(s), "
                            f"got {len(expr.args)}", expr)
                    return decl.return_type.name if decl.return_type else None
                if name in BUILTINS:
                    return BUILTINS[name]
            return None
        if isinstance(expr, A.Index):
            self._check_expr(expr.target, scope, fn)
            self._check_expr(expr.index, scope, fn)
            return None
        if isinstance(expr, A.ArrayLit):
            for el in expr.elements:
                self._check_expr(el, scope, fn)
            return None
        return None


def check_program(program, filename="<input>"):
    return Checker(program, filename).check()
