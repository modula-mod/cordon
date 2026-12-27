# Multimodality in Cordon

Status: foundation proofs (2026-12-26), toy scale, Cordon-native.

Cordon's intelligence substrate is not text-only. Three modality
proofs exist, all trained in Cordon from Cordon-generated data,
no foreign runtimes or pretrained weights:

- **Image**: a conditional decoder (class + geometric latent ->
  16x16 RGB) trained on procedural shapes; generated PPMs pass
  numeric recognition checks (centroid, area, profile,
  correlation). Module: runtime/media.cor (PPM P6 read/write).
- **Audio/voice**: waveforms mu-law quantised to 256 levels are
  a token stream; the stock LM trains and generates on it
  unchanged; output decoded to WAV. (media.cor: WAV 16-bit PCM
  read/write, mu-law encode/decode.)
- **Video**: frame sequences (PPM set + manifest) with a
  frame-to-frame predictor; autoregressive rollout error is
  measured per frame and grows — recorded, not hidden.

Scale honesty: these are substrate proofs (~130-230k parameters,
16x16 frames, 4 kHz audio), not capability claims. The path
upward is capacity and sequence modelling, in Cordon, under the
same evidence discipline as the text programme (frozen
evaluation, exact artifacts, capability measured separately
from loss).
