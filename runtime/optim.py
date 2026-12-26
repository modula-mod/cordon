"""Optimizers (Engineering Spec ch.08 s.033; Master Spec s.08).

SGD and AdamW over Cordon Tensors. AdamW uses decoupled weight decay
(Loshchilov & Hutter) — the decay is not folded into the gradient.
Optimizers never invent gradients: a parameter with grad=None is skipped,
and step() reports how many parameters were actually updated.
"""


class SGD:
    def __init__(self, params, lr=0.01, momentum=0.0, weight_decay=0.0):
        self.params = list(params)
        self.lr, self.momentum, self.weight_decay = lr, momentum, weight_decay
        self._velocity = [None] * len(self.params)

    def zero_grad(self):
        for p in self.params:
            p.zero_grad()

    def step(self):
        updated = 0
        for i, p in enumerate(self.params):
            if p.grad is None:
                continue
            if self._velocity[i] is None:
                self._velocity[i] = [0.0] * p.numel
            v = self._velocity[i]
            for j in range(p.numel):
                g = p.grad[j] + self.weight_decay * p.data[j]
                v[j] = self.momentum * v[j] + g
                p.data[j] -= self.lr * v[j]
            updated += 1
        return updated


class AdamW:
    def __init__(self, params, lr=0.001, betas=(0.9, 0.999), eps=1e-8, weight_decay=0.0):
        self.params = list(params)
        self.lr, self.betas, self.eps, self.weight_decay = lr, betas, eps, weight_decay
        self._m = [None] * len(self.params)
        self._v = [None] * len(self.params)
        self._t = 0

    def zero_grad(self):
        for p in self.params:
            p.zero_grad()

    def step(self):
        self._t += 1
        b1, b2 = self.betas
        updated = 0
        for i, p in enumerate(self.params):
            if p.grad is None:
                continue
            if self._m[i] is None:
                self._m[i] = [0.0] * p.numel
                self._v[i] = [0.0] * p.numel
            m, v = self._m[i], self._v[i]
            bias1 = 1.0 - b1 ** self._t
            bias2 = 1.0 - b2 ** self._t
            for j in range(p.numel):
                g = p.grad[j]
                m[j] = b1 * m[j] + (1.0 - b1) * g
                v[j] = b2 * v[j] + (1.0 - b2) * g * g
                m_hat = m[j] / bias1
                v_hat = v[j] / bias2
                # decoupled weight decay first, then the adaptive step
                p.data[j] -= self.lr * self.weight_decay * p.data[j]
                p.data[j] -= self.lr * m_hat / (v_hat ** 0.5 + self.eps)
            updated += 1
        return updated
