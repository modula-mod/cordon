"""Cordon runtime (Phase C, v0.2): differentiable tensors + optimizers.

Pure Python, standard library only — the reference implementation of the
Cordon tensor semantics (ADR-001). No numpy, no third-party ML framework:
every number here is computed by this code, and every gradient is checked
against finite differences in tests/.
"""

__version__ = "0.2.0"
