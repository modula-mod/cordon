"""Cordon reference compiler (Phase B, v0.1).

A minimal, honest reference implementation of the Cordon language:
lexer -> parser -> AST -> checker -> tree-walking interpreter for the
scalar subset. AI declarations (model / train / evaluate / improve) are
parsed and checked; executing them is Phase D+ and the toolchain says
so explicitly rather than pretending.
"""

__version__ = "0.1.0"
