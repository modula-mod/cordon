# Cordon One RC1 — VPS Deployment Kit

Production packaging for the frozen **Cordon One RC1** baseline (`49f88ec`, on `main` at `14d9a64`).
Everything is built from source, verified against the frozen checkpoint SHA-256 digests, and served on
**loopback only** (`127.0.0.1:8080`) behind a TLS reverse proxy. Nothing in this kit deploys remotely.

All kit files live in `deploy/vps/`:

| File | Purpose |
| :--- | :--- |
| `install_vps.sh` | Idempotent one-command installer/updater (build, verify, install, enable, health check) |
| `cordon-one.service` | systemd unit (non-root `cordon` user, resource limits, hardening, SHA-256 `ExecStartPre`) |
| `cordon-one-launch.sh` | Supervises the RC1 backend + loopback gateway; saves state on stop, restores it on boot |
| `cordon_one_redirect.c` | `LD_PRELOAD` shim: forces loopback bind, redirects session files to the state dir |
| `cordon_one_gateway.c` | Loopback gateway adding `/chat`, `/memory`, `/status`, 64 KiB body cap, optional bearer token |
| `verify_checkpoints.sh` | Checks all three RC1 checkpoints against `runs/SHA256SUMS_ONE.txt` and the pinned digests |
| `healthcheck.sh` | `GET /health`, `POST /chat`, `GET /memory`, `GET /status` |
| `backup_state.sh` / `restore_state.sh` | Timestamped snapshot + SHA-256 manifest, verified atomic restore |
| `smoke_test_local.sh` | Root-free end-to-end loopback test |
| `Caddyfile.example`, `nginx-cordon-one.conf.example` | TLS reverse-proxy templates |

## 1. Requirements

- Linux VPS, x86-64, **≤ 4 GB RAM** is enough (RC1 backend peak ≈ 136–180 MB; gateway ≈ 2 MB).
- systemd ≥ 247 (for `IPAddressAllow=`), `g++` or `clang++` with C++20, `gcc`, `curl`, `python3` (smoke test only), `tar`, `sha256sum`.
- ~1 GB free disk for the build; ~60 MB installed (three 18.9 MB checkpoints + binaries).
- Ports 80/443 open for the reverse proxy only. **Do not open 8080/8081.**

## 2. Checkpoint transfer and verification

The frozen checkpoints are not in git. Copy them from the training host:

```bash
scp runs/cordon_one_core.cinf runs/cordon_one_binder.cinf runs/cordon_one_exec.cinf runs/SHA256SUMS_ONE.txt vps:/srv/cordon-rc1/
ssh vps 'cd /srv/cordon-rc1 && mkdir -p runs && mv cordon_one_*.cinf runs/ && sha256sum -c runs/SHA256SUMS_ONE.txt'
```

Expected digests (pinned in `verify_checkpoints.sh`):

```
c2a6e51450e0e08209514894182a6cefbd31f635e1f55897a4890400fdb25d56  runs/cordon_one_core.cinf
697db05c7c985b2250a9e970f3dba0c49dcb0ff14afa9c9ea0cf90bc9cd4b51a  runs/cordon_one_binder.cinf
20d191969de4f3d865a704d0c940c1c25d9771d1ca9e7513ca7e841a658f7490  runs/cordon_one_exec.cinf
```

The installer refuses to install, and systemd refuses to boot (`ExecStartPre`), if any digest differs.

## 3. One-command install

```bash
git clone <cordon repo> cordon && cd cordon && git checkout ops/cordon-one-vps-kit   # or main once merged
sudo CHECKPOINT_SRC=/srv/cordon-rc1/runs bash deploy/vps/install_vps.sh
```

The installer:
1. verifies the checkpoints;
2. builds the self-hosted compiler and proves the fixpoint (`stage2 == stage3`), then builds `cordon-one`, the gateway and the shim;
3. creates the system user `cordon`;
4. installs into `/opt/cordon-one` (`bin/`, `lib/`, `build/cordon` for sandboxed `.cor` execution, `runs/` checkpoints mode 0444), keeping the previous install as `/opt/cordon-one.previous`;
5. creates `/var/lib/cordon-one/sessions` (never wiped by updates);
6. installs, enables and restarts `cordon-one.service`;
7. runs `healthcheck.sh` against `127.0.0.1:8080`.

Re-running the same command updates the installation in place.

Staging without root or systemd: `DESTDIR=/tmp/stage bash deploy/vps/install_vps.sh`.

## 4. Why the shim and gateway exist

The frozen RC1 binary is not modified. Two RC1 behaviours need deployment handling:

- RC1's `net_listen` binds `0.0.0.0`. The shim (`LD_PRELOAD`) rewrites IPv4 wildcard binds to `127.0.0.1`; the unit also sets `IPAddressDeny=any` / `IPAddressAllow=localhost`.
- RC1 writes HTTP sessions to the fixed path `/tmp/cordon_one_sess_<id>.{cinf,cnod}`, which `PrivateTmp=true` would discard. The shim redirects these to `/var/lib/cordon-one/sessions/` and refuses session ids containing `/`, `\` or `..`.
- RC1 exposes `GET /health`, `POST /v1/chat`, `POST /v1/session/save`, `POST /v1/session/load`. The gateway on `127.0.0.1:8080` forwards to the backend on `127.0.0.1:8081` and adds `POST /chat` (= `/v1/chat`), `GET /status` (health + gateway info) and `GET /memory` (live Nodus records as JSON, taken through the backend's own session save).
- Sandboxed `.cor` execution compiles with `./build/cordon` relative to the working directory, so `build/cordon` is installed in `/opt/cordon-one`.

RC1 keeps **one shared conversational state** per process; `session_id` only names the file used by save/load.
The launcher saves the live state to `sessions/cordon_one_sess_default.{cinf,cnod}` on clean shutdown and reloads it on boot (`CORDON_AUTOLOAD=0` disables reload).

## 5. systemd service

```bash
systemctl status cordon-one
journalctl -u cordon-one -f
curl -s http://127.0.0.1:8080/health
```

Unit highlights: `User=cordon`, `Restart=on-failure`, `RestartSec=5`, `MemoryMax=4G`, `MemoryHigh=1G`, `CPUQuota=400%`,
`NoNewPrivileges=true`, `PrivateTmp=true`, `ProtectSystem=strict`, `ReadWritePaths=/var/lib/cordon-one`,
`ExecStartPre=/opt/cordon-one/bin/verify_checkpoints.sh /opt/cordon-one`.

Optional loopback bearer token (defence in depth behind the proxy):

```bash
sudo install -d -m 0750 /etc/cordon-one
echo "CORDON_API_TOKEN=$(openssl rand -hex 32)" | sudo tee /etc/cordon-one/cordon-one.env >/dev/null
sudo chmod 0640 /etc/cordon-one/cordon-one.env
sudo systemctl edit cordon-one   # add: [Service]\nEnvironmentFile=/etc/cordon-one/cordon-one.env
sudo systemctl restart cordon-one
```

With a token set, every gateway path except `GET /health` requires `Authorization: Bearer <token>`.

## 6. TLS reverse proxy

**nginx** (`limit_req` rate limiting is built in):

```bash
sudo cp deploy/vps/nginx-cordon-one.conf.example /etc/nginx/sites-available/cordon-one
# edit server_name + certificate paths; create the token map described in the file
printf '"Bearer %s" 1;\n' "$(openssl rand -hex 32)" | sudo tee /etc/nginx/cordon-one-token.map
sudo ln -s /etc/nginx/sites-available/cordon-one /etc/nginx/sites-enabled/
sudo nginx -t && sudo systemctl reload nginx
```

**Caddy** (automatic TLS):

```bash
sudo cp deploy/vps/Caddyfile.example /etc/caddy/Caddyfile   # edit domain
# give Caddy CORDON_API_TOKEN via a systemd drop-in
sudo caddy validate --config /etc/caddy/Caddyfile && sudo systemctl reload caddy
```

Both templates terminate TLS, require `Authorization: Bearer <token>` on every path except `/health`, and cap request bodies at 64 KB (RC1 reads at most 64 KiB). nginx rate-limits to 60 requests/minute per IP (burst 20). Caddy rate limiting needs the `caddy-ratelimit` plugin; the template includes it commented out.

Client example:

```bash
curl -s https://cordon.example.com/health
curl -s -X POST https://cordon.example.com/chat -H "Authorization: Bearer $TOKEN" \
  -H 'Content-Type: application/json' -d '{"session_id":"me","message":"Remember that my server port = 8080."}'
```

## 7. Backup and restore

```bash
sudo bash /opt/cordon-one/bin/backup_state.sh                 # -> /var/lib/cordon-one-backups/cordon-one-state-<UTC>.tar.gz (+ .sha256)
sudo bash /opt/cordon-one/bin/restore_state.sh /var/lib/cordon-one-backups/cordon-one-state-<UTC>.tar.gz
```

- Backup stops `cordon-one` briefly if it is running (so the launcher's shutdown save is included), copies `/var/lib/cordon-one` (CNOD Nodus memory + CINF sessions), writes `MANIFEST.sha256`, and keeps the newest 14 snapshots (`KEEP=`).
- Restore verifies the archive checksum, every file's SHA-256, and CNOD1/CINF magic bytes, then swaps the state directory atomically. The previous state is kept as `/var/lib/cordon-one.pre-restore-<UTC>`. The service is stopped and restarted if it was running.
- `STATE_DIR=`, `SERVICE=` and `BACKUP_DIR` override defaults (use `SERVICE=` when not using systemd).

## 8. Rollback

To the previous installation (kept by the last update):

```bash
sudo systemctl stop cordon-one
sudo mv /opt/cordon-one /opt/cordon-one.failed && sudo mv /opt/cordon-one.previous /opt/cordon-one
sudo systemctl start cordon-one && bash /opt/cordon-one/bin/healthcheck.sh
```

To the frozen RC1 baseline specifically: re-run the installer from the RC1 sources with the frozen RC1 checkpoints; `verify_checkpoints.sh` fails if the checkpoints are not exactly the pinned RC1 digests. State in `/var/lib/cordon-one` is preserved across installs and rollbacks; restore a backup (section 7) if a rollback needs older state.

## 9. Health monitoring

```bash
bash /opt/cordon-one/bin/healthcheck.sh http://127.0.0.1:8080
curl -s http://127.0.0.1:8080/status     # health + backend pid + state dir
curl -s http://127.0.0.1:8080/memory     # live Nodus records
systemctl show cordon-one -p MemoryCurrent -p MemoryPeak -p NRestarts -p ActiveState
```

A simple cron/systemd-timer monitor can alert when `healthcheck.sh` exits non-zero. systemd restarts the service automatically on failure, and the boot-time SHA-256 check keeps a corrupted or swapped checkpoint from ever serving.

## 10. Local verification (no root)

```bash
bash deploy/vps/smoke_test_local.sh
```

Verifies the frozen checkpoints, stages an install root, boots the real RC1 backend + gateway on free loopback ports, checks loopback-only binding, `/health`, `/status`, multi-turn `/chat` (Nodus store, recall, update, sandboxed `.cor` arithmetic), `/memory`, session persistence, traversal refusal, the 413 body cap, latency and peak `VmHWM`, backup + restore (including tamper rejection), clean shutdown, and that the frozen checkpoints were not modified. Prints `SMOKE TEST PASS` or `SMOKE TEST FAIL`.

---

## 8. Integrated RC2 Verification (Loopback Smoke, Session Isolation, Memory Limits & Recovery)

After merging `cordon-one/release-rc2`, `pandora/adaptive-engine`, and `dataset/cordon-dataset-01` into `ops/cordon-one-vps-kit`, the integrated binary (`build/cordon-one`, compiler fixpoint `stage2 == stage3` byte-identical at `314,796` bytes) was verified against both frozen **RC1** (`deploy/vps/smoke_test_local.sh`, **PASS**) and frozen **RC2** (`deploy/vps/verify_rc2_integrated.sh`, **ALL_PASS**):

| Gate | Verified Result (Integrated RC2) |
| :--- | :--- |
| **Checkpoint Integrity** | `sha256sum -c --strict runs/SHA256SUMS_ONE_RC2.txt` -> **OK** (`core=ed64f0b9c76bddba`, `binder=fc7612772a429bff`, `exec=20d191969de4f3d8`); frozen RC1 untouched |
| **Loopback Smoke & Cache** | `GET /health` HTTP 200 (`version: cordon-one-rc2`), loopback-only bind, Nodus store/recall **`cold = 125 ms -> warm = 20 ms`** (`6.25x` cache speedup) |
| **Session Isolation** | **PASS** — Concurrent/interleaved isolated RC2 sessions (`Alpha` with `alpha token = 4242`, `Beta` with `beta token = 9876`); zero cross-session leakage in `/chat` or `/memory` |
| **Memory Limits** | **PASS** — RC2 backend `VmHWM = 136.34 MB` + gateway `VmHWM = 1.86 MB` = **`138.20 MB` total** (`<< 1 GB` `MemoryHigh` and `<< 4 GB` `MemoryMax` in `cordon-one.service`) |
| **Recovery & Tamper Gate** | **PASS** — `backup_state.sh` snapshot -> live mutation (`1111`) -> shutdown -> `restore_state.sh` -> reboot -> exact pre-mutation recall (`4242`); 1-byte tampered snapshot **REJECTED** |

Reproducible command:

```bash
bash deploy/vps/smoke_test_local.sh
bash deploy/vps/verify_rc2_integrated.sh
```
