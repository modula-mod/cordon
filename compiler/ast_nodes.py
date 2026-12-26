"""Cordon AST nodes. Every node carries its source line/col."""
from dataclasses import dataclass, field


@dataclass
class Node:
    line: int = 0
    col: int = 0


# ---- Types ----
@dataclass
class TypeRef(Node):
    name: str = ""
    args: list = field(default_factory=list)  # TypeRef | int | str (dims / idents)

    def render(self):
        if not self.args:
            return self.name
        inner = ", ".join(a.render() if isinstance(a, TypeRef) else str(a) for a in self.args)
        return f"{self.name}<{inner}>"


# ---- Expressions ----
@dataclass
class IntLit(Node):
    value: int = 0


@dataclass
class FloatLit(Node):
    value: float = 0.0


@dataclass
class StringLit(Node):
    value: str = ""


@dataclass
class BoolLit(Node):
    value: bool = False


@dataclass
class Ident(Node):
    name: str = ""


@dataclass
class Binary(Node):
    op: str = ""
    left: object = None
    right: object = None


@dataclass
class Unary(Node):
    op: str = ""
    operand: object = None


@dataclass
class Call(Node):
    callee: object = None
    args: list = field(default_factory=list)       # positional exprs
    kwargs: list = field(default_factory=list)     # list[(name, expr)]


@dataclass
class ArrayLit(Node):
    elements: list = field(default_factory=list)


@dataclass
class Index(Node):
    target: object = None
    index: object = None


# ---- Statements ----
@dataclass
class LetStmt(Node):
    name: str = ""
    type_ref: object = None
    value: object = None
    mutable: bool = False


@dataclass
class AssignStmt(Node):
    name: str = ""
    value: object = None


@dataclass
class ExprStmt(Node):
    expr: object = None


@dataclass
class ReturnStmt(Node):
    value: object = None


@dataclass
class IfStmt(Node):
    cond: object = None
    then_block: list = field(default_factory=list)
    else_block: list = field(default_factory=list)


@dataclass
class WhileStmt(Node):
    cond: object = None
    body: list = field(default_factory=list)


@dataclass
class BreakStmt(Node):
    pass


@dataclass
class ContinueStmt(Node):
    pass


# ---- Declarations ----
@dataclass
class FnDecl(Node):
    name: str = ""
    params: list = field(default_factory=list)  # list[(name, TypeRef)]
    return_type: object = None                  # TypeRef | None
    body: list = field(default_factory=list)


@dataclass
class Prop(Node):
    """A `name: expr;` property inside model/train/evaluate/improve blocks."""
    name: str = ""
    value: object = None


@dataclass
class AIDecl(Node):
    """model / train / evaluate / improve / deploy declaration."""
    kind: str = ""        # 'model' | 'train' | 'evaluate' | 'improve' | 'deploy'
    target: str = ""      # declared / referenced model name
    props: list = field(default_factory=list)  # list[Prop]


@dataclass
class StructDecl(Node):
    name: str = ""
    fields: list = field(default_factory=list)  # list[(name, TypeRef)]


@dataclass
class Program(Node):
    decls: list = field(default_factory=list)
