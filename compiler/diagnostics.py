"""Compiler diagnostics: source-located, human-readable, deterministic."""


class Diagnostic(Exception):
    def __init__(self, message, line, col, filename="<input>"):
        super().__init__(message)
        self.message = message
        self.line = line
        self.col = col
        self.filename = filename

    def render(self):
        return f"{self.filename}:{self.line}:{self.col}: error: {self.message}"


class LexError(Diagnostic):
    pass


class ParseError(Diagnostic):
    pass


class CheckError(Diagnostic):
    pass


class CordonRuntimeError(Diagnostic):
    pass


class NotYetImplementedPhase(Diagnostic):
    """Raised when a valid declaration belongs to a later roadmap phase.

    This is a deliberate, explicit diagnostic — never a silent no-op and
    never a fake success.
    """
    pass
