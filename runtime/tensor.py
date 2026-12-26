"""Differentiable tensors with reverse-mode autograd.

Engineering Spec ch.06 (IR / differentiation), ch.08 s.032 (forward,
backward, autograd); Master Spec s.08 (built-in AI primitives).

Design (v0.2, reference implementation):
- Data is a flat list of floats plus a shape tuple; NumPy-style broadcasting
  for elementwise ops; 2-D matmul; sum/mean reductions; relu/tanh/sigmoid/
  exp/log activations and arithmetic.
- Every op records its parents and a local backward closure; .backward()
  walks the graph in reverse topological order and accumulates .grad.
- Memory accounting is first-class: every Tensor knows its numel and its
  f64 byte size (nbytes), per Master Spec s.06 memory budgeting.
- Determinism: randn takes an explicit seed (random.Random), never global
  state.
"""
import math
import random
from itertools import product as _cartesian


def _strides(shape):
    strides, acc = [], 1
    for dim in reversed(shape):
        strides.append(acc)
        acc *= dim
    return tuple(reversed(strides))


def _numel(shape):
    n = 1
    for d in shape:
        n *= d
    return n


def _broadcast_shape(a, b):
    out = []
    for i in range(1, max(len(a), len(b)) + 1):
        da = a[-i] if i <= len(a) else 1
        db = b[-i] if i <= len(b) else 1
        if da != db and da != 1 and db != 1:
            raise ValueError(f"shapes {a} and {b} are not broadcast-compatible")
        out.append(max(da, db))
    return tuple(reversed(out))


def _unravel(flat, shape):
    idx = []
    for stride in _strides(shape):
        idx.append(flat // stride)
        flat %= stride
    return tuple(idx)


def _broadcast_index(out_idx, out_shape, in_shape):
    """Map an output index to the flat input index under broadcasting."""
    offset = len(out_shape) - len(in_shape)
    flat = 0
    in_strides = _strides(in_shape)
    for axis, dim in enumerate(in_shape):
        oi = out_idx[offset + axis]
        if dim == 1:
            oi = 0
        flat += oi * in_strides[axis]
    return flat


def _flatten_nested(data):
    if isinstance(data, (int, float)):
        return [float(data)], ()
    if isinstance(data, (list, tuple)):
        if len(data) == 0:
            return [], (0,)
        flat, child_shape = [], None
        for item in data:
            f, s = _flatten_nested(item)
            if child_shape is None:
                child_shape = s
            elif s != child_shape:
                raise ValueError("nested data is not rectangular")
            flat.extend(f)
        return flat, (len(data),) + child_shape
    raise TypeError(f"cannot build a Tensor from {type(data).__name__}")


class Tensor:
    __slots__ = ("data", "shape", "requires_grad", "grad", "_parents", "_backward", "_op")

    def __init__(self, data, shape=None, requires_grad=False, _parents=(), _op=""):
        if shape is None:
            flat, inferred = _flatten_nested(data)
            self.data, self.shape = flat, inferred
        else:
            self.shape = tuple(shape)
            if isinstance(data, (int, float)):
                flat = [float(data)]
            else:
                flat = [float(x) for x in data]
            if len(flat) != _numel(self.shape):
                raise ValueError(f"data length {len(flat)} does not match shape {self.shape}")
            self.data = flat
        self.requires_grad = requires_grad
        self.grad = None
        self._parents = tuple(_parents)
        self._backward = lambda: None
        self._op = _op

    # -- basic properties --
    @property
    def numel(self):
        return _numel(self.shape)

    @property
    def nbytes(self):
        """f64 storage cost of the data buffer (Master Spec s.06 budgeting)."""
        return self.numel * 8

    @property
    def ndim(self):
        return len(self.shape)

    def to_nested(self):
        if self.shape == ():
            return self.data[0]
        def build(flat, shape):
            if len(shape) == 1:
                return flat[:shape[0]]
            step = _numel(shape[1:])
            return [build(flat[i * step:(i + 1) * step], shape[1:]) for i in range(shape[0])]
        return build(self.data, self.shape)

    def __repr__(self):
        return f"Tensor(shape={self.shape}, data={self.to_nested()})"

    # -- constructors --
    @staticmethod
    def zeros(shape, requires_grad=False):
        shape = tuple(shape)
        return Tensor([0.0] * _numel(shape), shape, requires_grad)

    @staticmethod
    def ones(shape, requires_grad=False):
        shape = tuple(shape)
        return Tensor([1.0] * _numel(shape), shape, requires_grad)

    @staticmethod
    def randn(shape, seed, scale=1.0, requires_grad=False):
        shape = tuple(shape)
        rng = random.Random(seed)
        return Tensor([rng.gauss(0.0, scale) for _ in range(_numel(shape))], shape, requires_grad)

    # -- autograd core --
    def _accumulate_grad(self, grad_flat):
        if self.grad is None:
            self.grad = [0.0] * self.numel
        for i, g in enumerate(grad_flat):
            self.grad[i] += g

    def backward(self, gradient=None):
        if gradient is None:
            if self.numel != 1:
                raise ValueError("backward() on a non-scalar needs an explicit gradient")
            gradient = [1.0]
        topo, visited = [], set()
        def build(node):
            if id(node) in visited:
                return
            visited.add(id(node))
            for parent in node._parents:
                build(parent)
            topo.append(node)
        build(self)
        self._accumulate_grad(list(gradient))
        for node in reversed(topo):
            node._backward()

    def zero_grad(self):
        self.grad = None

    def detach(self):
        return Tensor(list(self.data), self.shape, requires_grad=False)

    # -- elementwise binary ops with broadcasting --
    def _elementwise(self, other, fwd, d_left, d_right, op_name):
        other = other if isinstance(other, Tensor) else Tensor(float(other), ())
        out_shape = _broadcast_shape(self.shape, other.shape)
        out_data = []
        for flat in range(_numel(out_shape)):
            idx = _unravel(flat, out_shape)
            a = self.data[_broadcast_index(idx, out_shape, self.shape)]
            b = other.data[_broadcast_index(idx, out_shape, other.shape)]
            out_data.append(fwd(a, b))
        requires = self.requires_grad or other.requires_grad
        out = Tensor(out_data, out_shape, requires, _parents=(self, other), _op=op_name)
        if requires:
            def _backward():
                if out.grad is None:
                    return
                for flat in range(_numel(out_shape)):
                    idx = _unravel(flat, out_shape)
                    ia = _broadcast_index(idx, out_shape, self.shape)
                    ib = _broadcast_index(idx, out_shape, other.shape)
                    a, b, g = self.data[ia], other.data[ib], out.grad[flat]
                    if self.requires_grad:
                        self._accumulate_grad_at(ia, g * d_left(a, b))
                    if other.requires_grad:
                        other._accumulate_grad_at(ib, g * d_right(a, b))
            out._backward = _backward
        return out

    def _accumulate_grad_at(self, flat_index, value):
        if self.grad is None:
            self.grad = [0.0] * self.numel
        self.grad[flat_index] += value

    def __add__(self, other):
        return self._elementwise(other, lambda a, b: a + b, lambda a, b: 1.0, lambda a, b: 1.0, "+")

    def __radd__(self, other):
        return self.__add__(other)

    def __sub__(self, other):
        return self._elementwise(other, lambda a, b: a - b, lambda a, b: 1.0, lambda a, b: -1.0, "-")

    def __rsub__(self, other):
        return Tensor(float(other), ())._elementwise(self, lambda a, b: a - b,
                                                      lambda a, b: 1.0, lambda a, b: -1.0, "-")
    def __mul__(self, other):
        return self._elementwise(other, lambda a, b: a * b, lambda a, b: b, lambda a, b: a, "*")

    def __rmul__(self, other):
        return self.__mul__(other)

    def __truediv__(self, other):
        return self._elementwise(other, lambda a, b: a / b,
                                 lambda a, b: 1.0 / b, lambda a, b: -a / (b * b), "/")
    def __neg__(self):
        return self * -1.0

    def pow(self, exponent):
        out = Tensor([x ** exponent for x in self.data], self.shape,
                     self.requires_grad, _parents=(self,), _op=f"**{exponent}")
        if self.requires_grad:
            def _backward():
                if out.grad is None:
                    return
                for i, x in enumerate(self.data):
                    self._accumulate_grad_at(i, out.grad[i] * exponent * (x ** (exponent - 1)))
            out._backward = _backward
        return out

    # -- unary elementwise --
    def _unary(self, fwd, deriv, op_name):
        out = Tensor([fwd(x) for x in self.data], self.shape,
                     self.requires_grad, _parents=(self,), _op=op_name)
        if self.requires_grad:
            def _backward():
                if out.grad is None:
                    return
                for i, x in enumerate(self.data):
                    self._accumulate_grad_at(i, out.grad[i] * deriv(x))
            out._backward = _backward
        return out

    def relu(self):
        return self._unary(lambda x: x if x > 0 else 0.0, lambda x: 1.0 if x > 0 else 0.0, "relu")

    def tanh(self):
        return self._unary(math.tanh, lambda x: 1.0 - math.tanh(x) ** 2, "tanh")

    def sigmoid(self):
        sig = lambda x: 1.0 / (1.0 + math.exp(-x))
        return self._unary(sig, lambda x: sig(x) * (1.0 - sig(x)), "sigmoid")

    def exp(self):
        return self._unary(math.exp, math.exp, "exp")

    def log(self):
        return self._unary(math.log, lambda x: 1.0 / x, "log")

    # -- reductions --
    def sum(self):
        total = math.fsum(self.data)
        out = Tensor([total], (), self.requires_grad, _parents=(self,), _op="sum")
        if self.requires_grad:
            def _backward():
                if out.grad is None:
                    return
                for i in range(self.numel):
                    self._accumulate_grad_at(i, out.grad[0])
            out._backward = _backward
        return out

    def mean(self):
        return self.sum() / float(self.numel)

    # -- shape ops --
    def reshape(self, new_shape):
        new_shape = tuple(new_shape)
        if _numel(new_shape) != self.numel:
            raise ValueError(f"cannot reshape {self.shape} ({self.numel}) to {new_shape}")
        out = Tensor(list(self.data), new_shape, self.requires_grad,
                     _parents=(self,), _op="reshape")
        if self.requires_grad:
            def _backward():
                if out.grad is None:
                    return
                for i, g in enumerate(out.grad):
                    self._accumulate_grad_at(i, g)
            out._backward = _backward
        return out

    @property
    def T(self):
        if self.ndim != 2:
            raise ValueError("T is defined for 2-D tensors in v0.2")
        rows, cols = self.shape
        data = [self.data[r * cols + c] for c in range(cols) for r in range(rows)]
        out = Tensor(data, (cols, rows), self.requires_grad, _parents=(self,), _op="T")
        if self.requires_grad:
            def _backward():
                if out.grad is None:
                    return
                for c in range(cols):
                    for r in range(rows):
                        self._accumulate_grad_at(r * cols + c, out.grad[c * rows + r])
            out._backward = _backward
        return out

    # -- matmul (2-D) --
    def matmul(self, other):
        if self.ndim != 2 or other.ndim != 2:
            raise ValueError(f"matmul is 2-D in v0.2, got {self.shape} @ {other.shape}")
        m, k = self.shape
        k2, n = other.shape
        if k != k2:
            raise ValueError(f"matmul shape mismatch: {self.shape} @ {other.shape}")
        out_data = [0.0] * (m * n)
        for i in range(m):
            for j in range(n):
                s = 0.0
                for p in range(k):
                    s += self.data[i * k + p] * other.data[p * n + j]
                out_data[i * n + j] = s
        requires = self.requires_grad or other.requires_grad
        out = Tensor(out_data, (m, n), requires, _parents=(self, other), _op="matmul")
        if requires:
            def _backward():
                if out.grad is None:
                    return
                g = out.grad
                if self.requires_grad:
                    # dA = G @ B^T
                    for i in range(m):
                        for p in range(k):
                            s = 0.0
                            for j in range(n):
                                s += g[i * n + j] * other.data[p * n + j]
                            self._accumulate_grad_at(i * k + p, s)
                if other.requires_grad:
                    # dB = A^T @ G
                    for p in range(k):
                        for j in range(n):
                            s = 0.0
                            for i in range(m):
                                s += self.data[i * k + p] * g[i * n + j]
                            other._accumulate_grad_at(p * n + j, s)
            out._backward = _backward
        return out

    def __matmul__(self, other):
        return self.matmul(other)


def mse_loss(predicted, target):
    """Mean squared error between two tensors of equal shape."""
    if predicted.shape != target.shape:
        raise ValueError(f"mse shape mismatch: {predicted.shape} vs {target.shape}")
    diff = predicted - target
    return (diff * diff).mean()
