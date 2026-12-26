"""Phase C tests: tensor values, autograd vs finite differences, optimizers,
and two real training proofs. Stdlib only.

The gradient checks are the Phase C acceptance gate (ROADMAP): analytic
gradients from reverse-mode autograd must match independent finite-
difference estimates — the independent reference calculation.
"""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from runtime.tensor import Tensor, mse_loss
from runtime.optim import SGD, AdamW


def finite_difference_grad(fn, tensors, eps=1e-6):
    """fn(*tensors) -> scalar Tensor. Returns numeric grads per tensor."""
    grads = []
    for t in tensors:
        g = [0.0] * t.numel
        for i in range(t.numel):
            orig = t.data[i]
            t.data[i] = orig + eps
            plus = fn(*tensors).data[0]
            t.data[i] = orig - eps
            minus = fn(*tensors).data[0]
            t.data[i] = orig
            g[i] = (plus - minus) / (2 * eps)
        grads.append(g)
    return grads


def check_grads(testcase, fn, tensors, tol=1e-4):
    for t in tensors:
        t.zero_grad()
    out = fn(*tensors)
    out.backward()
    numeric = finite_difference_grad(fn, tensors)
    for t, gnum in zip(tensors, numeric):
        testcase.assertIsNotNone(t.grad)
        for analytic, expected in zip(t.grad, gnum):
            testcase.assertAlmostEqual(analytic, expected, delta=tol)


class TensorValueTests(unittest.TestCase):
    def test_matmul_values(self):
        a = Tensor([[1.0, 2.0], [3.0, 4.0]])
        b = Tensor([[5.0, 6.0], [7.0, 8.0]])
        self.assertEqual((a @ b).to_nested(), [[19.0, 22.0], [43.0, 50.0]])

    def test_matmul_shape_mismatch(self):
        with self.assertRaises(ValueError):
            Tensor([[1.0, 2.0]]).matmul(Tensor([[1.0, 2.0]]))

    def test_broadcast_add(self):
        a = Tensor([[1.0, 2.0, 3.0], [4.0, 5.0, 6.0]])
        b = Tensor([10.0, 20.0, 30.0])
        self.assertEqual((a + b).to_nested(), [[11.0, 22.0, 33.0], [14.0, 25.0, 36.0]])

    def test_memory_accounting(self):
        t = Tensor.zeros((2, 3))
        self.assertEqual(t.numel, 6)
        self.assertEqual(t.nbytes, 48)

    def test_randn_is_deterministic(self):
        a = Tensor.randn((2, 2), seed=42)
        b = Tensor.randn((2, 2), seed=42)
        self.assertEqual(a.data, b.data)


class GradientCheckTests(unittest.TestCase):
    def test_add_mul_grads(self):
        a = Tensor([1.5, -2.0], requires_grad=True)
        b = Tensor([0.5, 3.0], requires_grad=True)
        check_grads(self, lambda x, y: ((x * y) + (x * x)).sum(), [a, b])

    def test_matmul_grads(self):
        a = Tensor([[0.3, -1.2], [2.0, 0.7]], requires_grad=True)
        b = Tensor([[1.1, 0.4], [-0.6, 0.9]], requires_grad=True)
        check_grads(self, lambda x, y: (x @ y).tanh().sum(), [a, b])

    def test_broadcast_grads(self):
        a = Tensor([[1.0, 2.0, 3.0], [0.5, -1.0, 2.0]], requires_grad=True)
        b = Tensor([0.3, -0.7, 1.2], requires_grad=True)
        check_grads(self, lambda x, y: ((x * y).relu()).sum(), [a, b])

    def test_div_and_log_grads(self):
        a = Tensor([1.3, 2.1], requires_grad=True)
        b = Tensor([0.7, 1.9], requires_grad=True)
        check_grads(self, lambda x, y: ((x / y) + x.log()).sum(), [a, b])

    def test_reshape_and_transpose_grads(self):
        a = Tensor([[0.2, 1.0], [-0.4, 0.8]], requires_grad=True)
        check_grads(self, lambda x: (x.T * x).sum() + x.reshape((4,)).pow(2).sum(), [a])


class TrainingProofTests(unittest.TestCase):
    def test_adamw_learns_linear_regression(self):
        # y = 3x + 2, learned from scratch by Cordon tensors + AdamW.
        xs = Tensor([[float(x)] for x in range(-4, 5)])
        ys = Tensor([[3.0 * x + 2.0] for x in range(-4, 5)])
        w = Tensor([[0.0]], requires_grad=True)
        b = Tensor([0.0], requires_grad=True)
        opt = AdamW([w, b], lr=0.05)
        first_loss = None
        for step in range(300):
            opt.zero_grad()
            pred = xs @ w + b
            loss = mse_loss(pred, ys)
            if first_loss is None:
                first_loss = loss.data[0]
            loss.backward()
            opt.step()
        final = mse_loss(xs @ w + b, ys).data[0]
        self.assertLess(final, first_loss * 0.001)
        self.assertAlmostEqual(w.data[0], 3.0, delta=0.05)
        self.assertAlmostEqual(b.data[0], 2.0, delta=0.05)

    def test_sgd_learns_too(self):
        xs = Tensor([[1.0], [2.0], [3.0], [4.0]])
        ys = Tensor([[2.0], [4.0], [6.0], [8.0]])
        w = Tensor([[0.0]], requires_grad=True)
        opt = SGD([w], lr=0.05)
        for _ in range(200):
            opt.zero_grad()
            loss = mse_loss(xs @ w, ys)
            loss.backward()
            opt.step()
        self.assertAlmostEqual(w.data[0], 2.0, delta=0.02)

    def test_mlp_learns_xor(self):
        # A 2-8-1 tanh MLP trained from random init on XOR, full batch.
        x = Tensor([[0.0, 0.0], [0.0, 1.0], [1.0, 0.0], [1.0, 1.0]])
        y = Tensor([[0.0], [1.0], [1.0], [0.0]])
        w1 = Tensor.randn((2, 8), seed=7, scale=1.0, requires_grad=True)
        b1 = Tensor.zeros((8,), requires_grad=True)
        w2 = Tensor.randn((8, 1), seed=11, scale=1.0, requires_grad=True)
        b2 = Tensor.zeros((1,), requires_grad=True)
        params = [w1, b1, w2, b2]
        opt = AdamW(params, lr=0.05)

        def forward():
            hidden = (x @ w1 + b1).tanh()
            return (hidden @ w2 + b2).sigmoid()

        losses = []
        for _ in range(1500):
            opt.zero_grad()
            loss = mse_loss(forward(), y)
            losses.append(loss.data[0])
            loss.backward()
            opt.step()
        self.assertLess(losses[-1], losses[0] * 0.05)
        preds = forward().to_nested()
        self.assertLess(preds[0][0], 0.25)
        self.assertGreater(preds[1][0], 0.75)
        self.assertGreater(preds[2][0], 0.75)
        self.assertLess(preds[3][0], 0.25)


if __name__ == "__main__":
    unittest.main()
