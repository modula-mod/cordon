"""Cordon reference compiler (v0.2: Phase B + Phase C).

A minimal, honest reference implementation of the Cordon language:
lexer -> parser -> AST -> checker -> tree-walking interpreter for the
scalar subset, with Tensor values backed by the differentiable tensor
runtime (runtime/). AI declarations (model / train / evaluate / improve)
are parsed and checked; executing them is Phase D+ and the toolchain
says so explicitly rather than pretending.
"""

__version__ = "0.2.0"
