"""Cordon Phase B test suite. Run: python3 -m unittest discover -s tests -v
Stdlib only — no third-party dependencies."""
import io
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from compiler.lexer import tokenize
from compiler.parser import parse_source
from compiler.checker import check_program
from compiler.interpreter import Interpreter, ensure_no_phase_blocked_execution
from compiler.diagnostics import Diagnostic, NotYetImplementedPhase
from compiler import ast_nodes as A

ROOT = Path(__file__).resolve().parent.parent


def compile_ok(source, filename="test.cor"):
    program = parse_source(source, filename)
    check_program(program, filename)
    return program


def run_source(source):
    program = compile_ok(source)
    out = []
    Interpreter(program, out=lambda *a: out.append(" ".join(str(x) for x in a))).run_main()
    return out


class LexerTests(unittest.TestCase):
    def test_keywords_and_numbers(self):
        toks = tokenize("fn main() { let x: f64 = 3e-4; }")
        values = [t.value for t in toks]
        self.assertIn("fn", values)
        self.assertIn("3e-4", values)
        kinds = {t.value: t.kind for t in toks}
        self.assertEqual(kinds["3e-4"], "FLOAT")

    def test_range_is_not_float_dot(self):
        toks = tokenize("1..10")
        self.assertEqual([t.value for t in toks if t.kind != "EOF"], ["1", "..", "10"])


class ParserTests(unittest.TestCase):
    def test_model_decl(self):
        program = compile_ok("model TinyLM { vocab: 32000; layers: 8; width: 512; heads: 8; }")
        decl = program.decls[0]
        self.assertIsInstance(decl, A.AIDecl)
        self.assertEqual(decl.target, "TinyLM")
        self.assertEqual(len(decl.props), 4)

    def test_precedence(self):
        program = compile_ok("fn f() -> i64 { return 1 + 2 * 3; }")
        fn = program.decls[0]
        ret = fn.body[0]
        self.assertEqual(ret.value.op, "+")
        self.assertEqual(ret.value.right.op, "*")


class CheckerTests(unittest.TestCase):
    def test_undefined_variable_is_error(self):
        with self.assertRaises(Diagnostic):
            compile_ok("fn main() { print(nope); }")

    def test_immutable_assignment_is_error(self):
        with self.assertRaises(Diagnostic):
            compile_ok("fn main() { let x: i64 = 1; x = 2; }")

    def test_train_requires_declared_model(self):
        with self.assertRaises(Diagnostic):
            compile_ok("train Ghost { steps: 10; }")

    def test_width_must_be_divisible_by_heads(self):
        with self.assertRaises(Diagnostic):
            compile_ok("model Bad { width: 500; heads: 8; }")

    def test_return_type_mismatch_is_error(self):
        with self.assertRaises(Diagnostic):
            compile_ok('fn f() -> i64 { return "text"; }')

    def test_wrong_arg_count_is_error(self):
        with self.assertRaises(Diagnostic):
            compile_ok("fn g(a: i64) -> i64 { return a; } fn main() { let x: i64 = g(1, 2); }")


class InterpreterTests(unittest.TestCase):
    def test_hello(self):
        out = run_source('fn main() { print("hi"); }')
        self.assertEqual(out, ["hi"])

    def test_arithmetic_and_loop(self):
        src = """
        fn main() {
            var total: i64 = 0;
            var i: i64 = 1;
            while i <= 10 { total = total + i; i = i + 1; }
            print(total);
        }"""
        self.assertEqual(run_source(src), ["55"])

    def test_recursion(self):
        src = """
        fn fib(n: i64) -> i64 {
            if n < 2 { return n; }
            return fib(n - 1) + fib(n - 2);
        }
        fn main() { print(fib(10)); }"""
        self.assertEqual(run_source(src), ["55"])


class ExampleTests(unittest.TestCase):
    def test_examples_check(self):
        for name in ("hello.cor", "numeric_kernel.cor", "tiny_lm.cor"):
            source = (ROOT / "examples" / name).read_text(encoding="utf-8")
            compile_ok(source, name)

    def test_hello_runs(self):
        source = (ROOT / "examples" / "hello.cor").read_text(encoding="utf-8")
        program = compile_ok(source, "hello.cor")
        out = []
        Interpreter(program, out=lambda *a: out.append(" ".join(str(x) for x in a))).run_main()
        self.assertTrue(any("Hello from Cordon" in line for line in out))

    def test_numeric_kernel_is_deterministic(self):
        source = (ROOT / "examples" / "numeric_kernel.cor").read_text(encoding="utf-8")
        program = compile_ok(source, "numeric_kernel.cor")
        results = []
        for _ in range(2):
            out = []
            Interpreter(program, out=lambda *a: out.append(" ".join(str(x) for x in a))).run_main()
            results.append(out)
        self.assertEqual(results[0], results[1])
        self.assertTrue(any("32.0" in line for line in results[0]))  # dot = 1*4+2*5+3*6 = 32

    def test_train_execution_is_refused_honestly(self):
        source = (ROOT / "examples" / "tiny_lm.cor").read_text(encoding="utf-8")
        program = compile_ok(source, "tiny_lm.cor")
        with self.assertRaises(NotYetImplementedPhase):
            ensure_no_phase_blocked_execution(program, "tiny_lm.cor")


if __name__ == "__main__":
    unittest.main()
