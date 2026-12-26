"""Cordon parser (Engineering Spec ch.05 s.021-s.022).

Recursive descent with error recovery at declaration boundaries.
Grammar v0.1:

  program     := decl*
  decl        := fn_decl | struct_decl | ai_decl
  fn_decl     := 'fn' IDENT '(' params? ')' ('->' type)? block
  struct_decl := 'struct' IDENT '{' (IDENT ':' type (';'|','))* '}'
  ai_decl     := ('model'|'train'|'evaluate'|'improve'|'deploy') IDENT
                 '{' (IDENT ':' expr ';')* '}'
  stmt        := let | var | return | if | while | break | continue
                 | IDENT '=' expr ';' | expr ';'
  expr        := or_expr
  or/and      := equality (('&&'|'||') equality)*
  equality    := comparison (('=='|'!=') comparison)*
  comparison  := term (('<'|'<='|'>'|'>=') term)*
  term        := factor (('+'|'-') factor)*
  factor      := unary (('*'|'/'|'%') unary)*
  unary       := ('-'|'!') unary | postfix
  postfix     := primary ( '(' args? ')' | '[' expr ']' )*
  primary     := INT | FLOAT | STRING | 'true' | 'false' | IDENT | '(' expr ')'
  args        := arg (',' arg)* ; arg := (IDENT ':')? expr
  type        := IDENT ('<' type_arg (',' type_arg)* '>')?
  type_arg    := type | INT | IDENT | '[' type_arg (',' type_arg)* ']'
"""
from . import ast_nodes as A
from .diagnostics import ParseError

AI_KINDS = {"model", "train", "evaluate", "improve", "deploy"}


class Parser:
    def __init__(self, tokens, filename="<input>"):
        self.tokens = tokens
        self.pos = 0
        self.filename = filename

    # -- token helpers --
    def peek(self, ahead=0):
        return self.tokens[min(self.pos + ahead, len(self.tokens) - 1)]

    def next(self):
        tok = self.tokens[self.pos]
        if self.pos < len(self.tokens) - 1:
            self.pos += 1
        return tok

    def at_sym(self, sym):
        t = self.peek()
        return t.kind == "SYM" and t.value == sym

    def at_kw(self, kw):
        t = self.peek()
        return t.kind == "KW" and t.value == kw

    def expect_sym(self, sym):
        t = self.peek()
        if not self.at_sym(sym):
            raise ParseError(f"expected '{sym}', found '{t.value or 'end of file'}'",
                             t.line, t.col, self.filename)
        return self.next()

    def expect_ident(self, what="identifier"):
        t = self.peek()
        if t.kind != "IDENT":
            raise ParseError(f"expected {what}, found '{t.value or 'end of file'}'",
                             t.line, t.col, self.filename)
        return self.next()

    # -- top level --
    def parse_program(self):
        decls = []
        while self.peek().kind != "EOF":
            decls.append(self.parse_decl())
        return A.Program(decls=decls, line=1, col=1)

    def parse_decl(self):
        t = self.peek()
        if t.kind == "KW" and t.value == "fn":
            return self.parse_fn()
        if t.kind == "KW" and t.value == "struct":
            return self.parse_struct()
        if t.kind == "KW" and t.value in AI_KINDS:
            return self.parse_ai_decl()
        raise ParseError(
            f"expected a declaration (fn, struct, model, train, evaluate, improve, deploy), found '{t.value}'",
            t.line, t.col, self.filename)

    def parse_fn(self):
        kw = self.next()  # fn
        name = self.expect_ident("function name")
        self.expect_sym("(")
        params = []
        if not self.at_sym(")"):
            while True:
                pname = self.expect_ident("parameter name")
                self.expect_sym(":")
                ptype = self.parse_type()
                params.append((pname.value, ptype))
                if self.at_sym(","):
                    self.next()
                    continue
                break
        self.expect_sym(")")
        return_type = None
        if self.at_sym("->"):
            self.next()
            return_type = self.parse_type()
        body = self.parse_block()
        return A.FnDecl(name=name.value, params=params, return_type=return_type,
                        body=body, line=kw.line, col=kw.col)

    def parse_struct(self):
        kw = self.next()  # struct
        name = self.expect_ident("struct name")
        self.expect_sym("{")
        fields = []
        while not self.at_sym("}"):
            fname = self.expect_ident("field name")
            self.expect_sym(":")
            ftype = self.parse_type()
            fields.append((fname.value, ftype))
            if self.at_sym(";") or self.at_sym(","):
                self.next()
        self.expect_sym("}")
        return A.StructDecl(name=name.value, fields=fields, line=kw.line, col=kw.col)

    def parse_ai_decl(self):
        kw = self.next()  # model/train/...
        target = self.expect_ident(f"{kw.value} target name")
        self.expect_sym("{")
        props = []
        while not self.at_sym("}"):
            pname = self.expect_ident("property name")
            self.expect_sym(":")
            value = self.parse_expr()
            self.expect_sym(";")
            props.append(A.Prop(name=pname.value, value=value, line=pname.line, col=pname.col))
        self.expect_sym("}")
        return A.AIDecl(kind=kw.value, target=target.value, props=props,
                        line=kw.line, col=kw.col)

    def parse_type(self):
        t = self.peek()
        if t.kind != "IDENT":
            raise ParseError(f"expected a type, found '{t.value}'", t.line, t.col, self.filename)
        self.next()
        args = []
        if self.at_sym("<"):
            self.next()
            while True:
                args.append(self.parse_type_arg())
                if self.at_sym(","):
                    self.next()
                    continue
                break
            self.expect_sym(">")
        return A.TypeRef(name=t.value, args=args, line=t.line, col=t.col)

    def parse_type_arg(self):
        t = self.peek()
        if self.at_sym("["):
            self.next()
            dims = []
            while True:
                dims.append(self.parse_type_arg())
                if self.at_sym(","):
                    self.next()
                    continue
                break
            self.expect_sym("]")
            return dims
        if t.kind == "INT":
            self.next()
            return int(t.value)
        if t.kind == "IDENT":
            # a nested type (e.g. f32 in Tensor<f32, ...>) or a symbolic dim name
            save = self.pos
            ref = self.parse_type()
            if ref.args:
                return ref
            return ref  # TypeRef with no args doubles as a symbolic name
        raise ParseError(f"unexpected token in type arguments: '{t.value}'",
                         t.line, t.col, self.filename)

    # -- statements --
    def parse_block(self):
        self.expect_sym("{")
        stmts = []
        while not self.at_sym("}"):
            if self.peek().kind == "EOF":
                t = self.peek()
                raise ParseError("unterminated block, expected '}'", t.line, t.col, self.filename)
            stmts.append(self.parse_stmt())
        self.expect_sym("}")
        return stmts

    def parse_stmt(self):
        t = self.peek()
        if t.kind == "KW" and t.value in ("let", "var"):
            self.next()
            name = self.expect_ident("variable name")
            type_ref = None
            if self.at_sym(":"):
                self.next()
                type_ref = self.parse_type()
            self.expect_sym("=")
            value = self.parse_expr()
            self.expect_sym(";")
            return A.LetStmt(name=name.value, type_ref=type_ref, value=value,
                             mutable=(t.value == "var"), line=t.line, col=t.col)
        if t.kind == "KW" and t.value == "return":
            self.next()
            value = None if self.at_sym(";") else self.parse_expr()
            self.expect_sym(";")
            return A.ReturnStmt(value=value, line=t.line, col=t.col)
        if t.kind == "KW" and t.value == "if":
            self.next()
            cond = self.parse_expr()
            then_block = self.parse_block()
            else_block = []
            if self.at_kw("else"):
                self.next()
                else_block = self.parse_block()
            return A.IfStmt(cond=cond, then_block=then_block, else_block=else_block,
                            line=t.line, col=t.col)
        if t.kind == "KW" and t.value == "while":
            self.next()
            cond = self.parse_expr()
            body = self.parse_block()
            return A.WhileStmt(cond=cond, body=body, line=t.line, col=t.col)
        if t.kind == "KW" and t.value == "break":
            self.next()
            self.expect_sym(";")
            return A.BreakStmt(line=t.line, col=t.col)
        if t.kind == "KW" and t.value == "continue":
            self.next()
            self.expect_sym(";")
            return A.ContinueStmt(line=t.line, col=t.col)
        # assignment: IDENT '=' expr ';'
        if t.kind == "IDENT" and self.peek(1).kind == "SYM" and self.peek(1).value == "=":
            self.next()
            self.next()
            value = self.parse_expr()
            self.expect_sym(";")
            return A.AssignStmt(name=t.value, value=value, line=t.line, col=t.col)
        expr = self.parse_expr()
        self.expect_sym(";")
        return A.ExprStmt(expr=expr, line=t.line, col=t.col)

    # -- expressions --
    def parse_expr(self):
        return self._binary_level(0)

    _LEVELS = [
        {"||"},
        {"&&"},
        {"==", "!="},
        {"<", "<=", ">", ">="},
        {"+", "-"},
        {"*", "/", "%"},
    ]

    def _binary_level(self, level):
        if level >= len(self._LEVELS):
            return self.parse_unary()
        left = self._binary_level(level + 1)
        while self.peek().kind == "SYM" and self.peek().value in self._LEVELS[level]:
            op = self.next()
            right = self._binary_level(level + 1)
            left = A.Binary(op=op.value, left=left, right=right, line=op.line, col=op.col)
        return left

    def parse_unary(self):
        t = self.peek()
        if t.kind == "SYM" and t.value in ("-", "!"):
            self.next()
            operand = self.parse_unary()
            return A.Unary(op=t.value, operand=operand, line=t.line, col=t.col)
        return self.parse_postfix()

    def parse_postfix(self):
        expr = self.parse_primary()
        while True:
            if self.at_sym("("):
                open_tok = self.next()
                args, kwargs = [], []
                if not self.at_sym(")"):
                    while True:
                        # named argument: IDENT ':' expr  (but not a plain expr)
                        if (self.peek().kind == "IDENT" and self.peek(1).kind == "SYM"
                                and self.peek(1).value == ":"):
                            kname = self.next()
                            self.next()  # ':'
                            kwargs.append((kname.value, self.parse_expr()))
                        else:
                            args.append(self.parse_expr())
                        if self.at_sym(","):
                            self.next()
                            continue
                        break
                self.expect_sym(")")
                expr = A.Call(callee=expr, args=args, kwargs=kwargs,
                              line=open_tok.line, col=open_tok.col)
                continue
            if self.at_sym("["):
                open_tok = self.next()
                idx = self.parse_expr()
                self.expect_sym("]")
                expr = A.Index(target=expr, index=idx, line=open_tok.line, col=open_tok.col)
                continue
            break
        return expr

    def parse_primary(self):
        t = self.peek()
        if t.kind == "INT":
            self.next()
            return A.IntLit(value=int(t.value), line=t.line, col=t.col)
        if t.kind == "FLOAT":
            self.next()
            return A.FloatLit(value=float(t.value), line=t.line, col=t.col)
        if t.kind == "STRING":
            self.next()
            return A.StringLit(value=t.value, line=t.line, col=t.col)
        if t.kind == "KW" and t.value in ("true", "false"):
            self.next()
            return A.BoolLit(value=(t.value == "true"), line=t.line, col=t.col)
        if t.kind == "IDENT":
            self.next()
            return A.Ident(name=t.value, line=t.line, col=t.col)
        if self.at_sym("["):
            open_tok = self.next()
            elements = []
            if not self.at_sym("]"):
                while True:
                    elements.append(self.parse_expr())
                    if self.at_sym(","):
                        self.next()
                        continue
                    break
            self.expect_sym("]")
            return A.ArrayLit(elements=elements, line=open_tok.line, col=open_tok.col)
        if self.at_sym("("):
            self.next()
            expr = self.parse_expr()
            self.expect_sym(")")
            return expr
        raise ParseError(f"expected an expression, found '{t.value or 'end of file'}'",
                         t.line, t.col, self.filename)


def parse_source(source, filename="<input>"):
    from .lexer import tokenize
    return Parser(tokenize(source, filename), filename).parse_program()
