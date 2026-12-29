# Pandora — Public Surface (Phase 2, Workstream D)

Decision and design record, 2026-12-29. Live at
https://pandora.modula.digital/ (API docs at /api.html).

## Architecture decision: Pandora vs Nodus

- **Pandora is a shared, read-only knowledge layer.** It serves licensed,
  public knowledge — the same for everyone who asks. Cordon One reads it
  today through `pandora-db/1`; Moliboos may read it later through the
  **same versioned API** (`pandora-db/1`, see docs/PANDORA-DB-API.md).
  No Moliboo connection is built by this workstream; the versioned API
  is the connection point when that work is authorised.
- **Nodus is each user's private memory.** Nodus content is personal,
  is never merged into Pandora, and is never public. There is no path —
  in code, in the proxy allowlist, or in operations — that copies Nodus
  data into Pandora or exposes it on the public surface.
- **The public layer contains only licensed content**: public domain,
  CC0, or CC-BY, per the standing licence allowlist (CC BY-SA is outside
  it until explicitly approved; quarantined sources stay out). Every hit
  carries provenance (source id, source title, location) and a public
  **era label**. Era labels matter: historical sources are historical
  knowledge, not modern authority, and citations keep them visible and
  unmerged.
- Abstention is part of the contract: `count: 0` means "no reliable
  source". The public page renders that as "No reliable source" — never
  an error, never a fabricated answer.

## Public-surface design

- DNS: `pandora.modula.digital` A record -> the VPS public IP
  (87.106.40.136), DNS-only (not proxied), TTL 300 — the same pattern as
  `cordon.modula.digital`. Created via the Cloudflare API (zone
  modula.digital).
- TLS: Let's Encrypt via certbot, webroot authenticator rooted at
  /srv/pandora-public/www — the same approach as the cordon vhosts.
  Certificate expires 2027-03-29; certbot renewal is scheduled.
- nginx vhost `/etc/nginx/conf.d/pandora.modula.digital.conf` (repo copy:
  `deploy/vps/nginx-pandora.modula.digital.conf`): HTTP -> HTTPS redirect
  with the ACME challenge exception, static site from
  `/srv/pandora-public/www`, and `/v1/` + `/health` proxied to the public
  proxy. Unlike the Cordon preview vhost there is **no Basic Auth** —
  reads are public. The preview's gate was not changed in any way.
- Public proxy `pandora-public/1` (`tools/pandora_public_proxy.py`, repo;
  deployed to /srv/pandora-public/bin/, systemd unit
  `pandora-public.service`, repo copy `deploy/vps/pandora-public.service`):
  a small dedicated Python service on loopback 127.0.0.1:18774 in front of
  the internal service on 127.0.0.1:18773, running as www-data with
  MemoryMax=128M, CPUQuota=50%, Restart=on-failure, NoNewPrivileges,
  PrivateTmp, ProtectSystem=strict. The internal `pandora-db.service`
  stays loopback-only (verified: 18773 is not reachable externally) and
  was not restarted.

## Limits (enforced server-side)

- Allowlist only: `GET /health`, `GET /v1/stats`,
  `POST /v1/search`, `POST /v1/atom`. All other methods/paths: 404/405.
  There is no write path and no bulk-dump endpoint — search and lookup
  only.
- Search `limit` is capped at **10** server-side, whatever the client
  asks (verified: a request for 999 returns 10).
- Rate limit: **60 requests/minute per IP** in the proxy (HTTP 429 on
  excess), plus nginx `limit_req` at 10 requests/second (burst 20).
- Payload: request body at most **4 KiB** (nginx `client_max_body_size 4k`
  and the proxy both enforce it); query/term at most 200 characters.
- `/v1/stats` is served with the internal `build` field stripped
  (internal paths and hashes are not public).

## Log separation

- Public traffic is logged by the proxy to
  **`/srv/pandora-public/logs/public-queries.jsonl`** (timestamp, client
  IP, kind, query/term, hit count, `surface: "public"`).
- The preview's private log at `/srv/pandora-db/logs/queries.jsonl` is
  untouched and separate: it records preview/internal traffic only. The
  two logs are never mixed.

## Web page

Plain static HTML/CSS/JS (`web/pandora/index.html`, `web/pandora/api.html`;
deployed to /srv/pandora-public/www/): a search box and a Webster's 1913
atom lookup, results rendered with full citations (source title, era
label, location) and provenance, abstention shown honestly as
"no reliable source", en-GB text. No write path anywhere on the page.

## Verification (2026-12-29)

- Public endpoints answer from outside: home 200, /api.html 200,
  /health 200, search and atom return cited hits with era labels.
- Write attempts refused: PUT /v1/search 404, DELETE /v1/atom 404,
  POST /admin 404, POST /v1/dump 404 (the proxy itself returns 405 for
  PUT/DELETE on its loopback port).
- Over-limit search (limit 999) capped at 10 hits.
- Nonsense query returns `count: 0` / `hits: []` (honest abstention).
- Cordon preview at cordon.modula.digital still returns **401**
  unauthenticated; its gate was not modified.
- api.modula.digital responsiveness (external, /health, 3 requests):
  before 0.84s / 0.55s / 0.77s (HTTP 404 — that path's normal response);
  after 0.61s / 0.74s / 0.58s — no regression. nginx -t passed before
  every reload.
