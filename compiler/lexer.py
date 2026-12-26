"""Cordon lexer (Engineering Spec ch.03 s.011, ch.05 s.021).

UTF-8 source, indentation-independent blocks, // line comments.
Produces tokens with 1-based line/col for diagnostics.
"""
from dataclasses import dataclass

from .diagnostics import LexError

KEYWORDS = {
    "fn", "let", "var", "return", "if", "else", "while", "for", "in",
    "true", "false", "struct", "enum", "trait", "model", "train",
    "evaluate", "improve", "deploy", "import", "from", "as", "break",
    "continue",
}

TWO_CHAR = {"==", "!=", "<=", ">=", "&&", "||", "->", ".."}
ONE_CHAR = set("(){}[]<>:;,.=+-*/%!@")


@dataclass
class Token:
    kind: str      # IDENT, INT, FLOAT, STRING, KW, SYM, EOF
    value: str
    line: int
    col: int


def tokenize(source, filename="<input>"):
    tokens = []
    i, line, col = 0, 1, 1
    n = len(source)

    def advance(count=1):
        nonlocal i, line, col
        for _ in range(count):
            if i < n and source[i] == "\n":
                line += 1
                col = 1
            else:
                col += 1
            i += 1

    while i < n:
        ch = source[i]
        if ch in " \t\r\n":
            advance()
            continue
        if source.startswith("//", i):
            while i < n and source[i] != "\n":
                advance()
            continue
        start_line, start_col = line, col
        if ch.isalpha() or ch == "_":
            j = i
            while j < n and (source[j].isalnum() or source[j] == "_"):
                j += 1
            word = source[i:j]
            advance(j - i)
            kind = "KW" if word in KEYWORDS else "IDENT"
            tokens.append(Token(kind, word, start_line, start_col))
            continue
        if ch.isdigit():
            j = i
            seen_dot = False
            while j < n and (source[j].isdigit() or (source[j] == "." and not seen_dot)):
                if source[j] == ".":
                    # '..' is the range operator, not a float dot
                    if j + 1 < n and source[j + 1] == ".":
                        break
                    seen_dot = True
                j += 1
            # exponent, e.g. 3e-4
            if j < n and source[j] in "eE":
                k = j + 1
                if k < n and source[k] in "+-":
                    k += 1
                if k < n and source[k].isdigit():
                    while k < n and source[k].isdigit():
                        k += 1
                    j = k
            text = source[i:j]
            advance(j - i)
            kind = "FLOAT" if (seen_dot or "e" in text or "E" in text) else "INT"
            tokens.append(Token(kind, text, start_line, start_col))
            continue
        if ch == '"':
            j = i + 1
            buf = []
            while j < n and source[j] != '"':
                if source[j] == "\\" and j + 1 < n:
                    esc = source[j + 1]
                    buf.append({"n": "\n", "t": "\t", '"': '"', "\\": "\\"}.get(esc, esc))
                    j += 2
                else:
                    buf.append(source[j])
                    j += 1
            if j >= n:
                raise LexError("unterminated string literal", start_line, start_col, filename)
            advance(j - i + 1)
            tokens.append(Token("STRING", "".join(buf), start_line, start_col))
            continue
        two = source[i:i + 2]
        if two in TWO_CHAR:
            advance(2)
            tokens.append(Token("SYM", two, start_line, start_col))
            continue
        if ch in ONE_CHAR:
            advance()
            tokens.append(Token("SYM", ch, start_line, start_col))
            continue
        raise LexError(f"unexpected character {ch!r}", start_line, start_col, filename)
    tokens.append(Token("EOF", "", line, col))
    return tokens
