"""Cordon CLI (Engineering Spec ch.18 s.087).

  cordon check <file.cor>   lex + parse + check; prints OK or a diagnostic
  cordon run   <file.cor>   check, then execute fn main() (scalar subset)
  cordon tokens <file.cor>  dump the token stream (compiler debugging)
  cordon version            print the toolchain version

Every command exits non-zero on a diagnostic. Nothing is faked: commands
that belong to later phases (train, package, deploy...) are not present
until they are real.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from compiler import __version__  # noqa: E402
from compiler.diagnostics import Diagnostic  # noqa: E402
from compiler.lexer import tokenize  # noqa: E402
from compiler.parser import parse_source  # noqa: E402
from compiler.checker import check_program  # noqa: E402
from compiler.interpreter import Interpreter, ensure_no_phase_blocked_execution  # noqa: E402

USAGE = __doc__


def _load(path):
    source = Path(path).read_text(encoding="utf-8")
    program = parse_source(source, filename=path)
    check_program(program, filename=path)
    return source, program


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if not argv or argv[0] in ("-h", "--help", "help"):
        print(USAGE)
        return 0
    cmd = argv[0]
    if cmd == "version":
        print(f"cordon {__version__} (reference compiler, Phases B+C)")
        return 0
    if cmd not in ("check", "run", "tokens") or len(argv) != 2:
        print(USAGE)
        return 2
    path = argv[1]
    try:
        if cmd == "tokens":
            source = Path(path).read_text(encoding="utf-8")
            for tok in tokenize(source, filename=path):
                print(f"{tok.line}:{tok.col} {tok.kind} {tok.value!r}")
            return 0
        _, program = _load(path)
        if cmd == "check":
            fns = sum(1 for d in program.decls if d.__class__.__name__ == "FnDecl")
            ais = [d for d in program.decls if d.__class__.__name__ == "AIDecl"]
            print(f"OK {path}: {len(program.decls)} declaration(s), {fns} fn, "
                  f"{len(ais)} AI declaration(s) — all checks passed")
            return 0
        if cmd == "run":
            ensure_no_phase_blocked_execution(program, filename=path)
            Interpreter(program, filename=path).run_main()
            return 0
    except Diagnostic as diag:
        print(diag.render(), file=sys.stderr)
        return 1
    except FileNotFoundError:
        print(f"error: file not found: {path}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
