# Cordon One local preview

This branch is for private testing on a Linux host. The useful features are source excerpts, user-controlled memory and narrow tools. The neural model is still learning. No model has been promoted. The public website and Moliboo have no connection to this server.

## Try it on the training host

The selected frozen example is step 73728. The service never follows the changing training pointer. It needs the local checkpoint, separate from Git.

```bash
cd /workspace/cordon-one-v1
(cd checkpoints/v1/s73728 && sha256sum --strict -c SHA256SUMS.txt)
build/cordon-one 73728
```

Wait for READY. From your computer, use the SSH alias for this VPS in a separate terminal.

```bash
ssh -N -L 18771:127.0.0.1:18771 YOUR_VPS_ALIAS
```

Open [the private chat](http://127.0.0.1:18771). Enter the temporary key printed by the launcher and choose a conversation name of 1–48 letters, digits, underscores or hyphens. Names are case sensitive. Reopen with the same name after a restart. Ctrl+C closes the server. No database or migration is needed.

1. Upload a short text file with a date and a budget on separate lines. Ask about each and inspect the cited filename and line. Ask for a summary or a detail missing from the file.
2. Say “Remember that my city is York.” Then say “Correction: my city is Norwich.” Ask “What is my city?” and “What was it before?” Use `/memory` or Sources & memory to review records. Say “Forget my city.” and ask again.
3. Try `Calculate (147 + 53) * 7`, `/code 103 * 2 + 5` and `/reference parallel for`. Check the status under each reply. Use Export to save the transcript.
4. Sign out, open a different conversation and check for isolation. Return to the original name and check that its history and documents persist.

**Privacy limits.** This is a single-owner tool. The current launch key can open every conversation. Sign-out clears the browser cookie. Restart rotates access. Chat history, files and a persistent signing key live in `checkpoints/v1/private` and are excluded from Git. Session snapshots are authenticated but stored in plaintext. Forget removes values from Nodus. Transcript text and prior exports still contain earlier turns. User content is never fed to training. Keep the directory private.

## Scope and HTTP contract

The native worker runs in a separate network namespace. A local relay listens only on 127.0.0.1 port 18771. The launcher requires Linux permissions for network and PID namespaces, iproute2, util-linux, GNU coreutils, OpenSSL, socat and Bubblewrap. Use the repository root as the working directory. Do not expose this service through a public proxy.

* POST `/open` takes form fields `session_id` and `key`. The signed HttpOnly SameSite=Strict cookie binds the name. POST `/logout` clears it. Requests must use the local Host and same origin when present.
* GET `/health` returns the version, exact checkpoint digest, step, parameter count and process peak RSS. GET `/`, `/history`, `/library` and `/export` use the authenticated browser session. POST `/upload` takes one multipart field named `document`. POST `/turn` takes a form message and optional controls.
* POST `/api/chat` and `/v1/chat` use UTF-8 JSON. Use a cookie or a Bearer launch key with a required session ID. The former path accepts the website's message and history fields for local contract tests. Up to six client history strings are accepted and ignored. Only the server owns session state.
* POST `/v1/stream` takes the same JSON and sends a UTF-8 text response ending with route, status and source. Neural output streams as it becomes available. Stop navigates away from the response frame. Cancellation depends on a detected disconnect during generation and cannot undo a saved turn.
* Valid modes are `assistant` (default), `retrieval`, `execution`, `neural` and `neural-think`. Length accepts `brief`, a normal default or `long`. Depth is a string, `0`, `1` or `3`. Brief and low thinking budgets are opt-in. The evaluator always uses 1,024 tokens or 2,048 for code unless EOS arrives earlier.

Example request and response shape

```json
{"session_id":"desk","message":"When is the kiln delivery?","history":[],"mode":"assistant","depth":"1"}
```

```json
{"session_id":"desk","reply":"The kiln delivery is booked for 18 July. [workshop.md · L2]","route":"retrieval","source":"workshop.md · L2 · 17eda39b32f716ea","status":"source excerpt","ms":12,"generated_tokens":0,"memory_mutations":0,"checkpoint_sha256":"f8a6446f10a84ac99a2f4685f12fa0b1c17a60fcc25f12804dbb95f6677872b8"}
```

With a logged-in browser, visit [health](http://127.0.0.1:18771/health). For a local API test on the VPS, use the running server's key through standard input to curl.

```bash
printf 'Authorization: Bearer %s\n' "$(cat checkpoints/v1/private/access)" | curl -fsS -H @- http://127.0.0.1:18771/health
printf 'Authorization: Bearer %s\n' "$(cat checkpoints/v1/private/access)" | curl -fsS -H @- --json '{"session_id":"desk","message":"Calculate 31 * 9"}' http://127.0.0.1:18771/api/chat
```

A single worker serializes turns. Each conversation accepts 128 turns, 4,096 bytes per message and up to eight distinct UTF-8 TXT, MD, CSV or TSV files. Limits are 256 KiB per file, 1 MiB total, 8,192 lines per file and 4,096 bytes per line. The line index uses English lexical matching and follow-up context. Summaries are excerpts. A relevant word can produce a misleading match. Check the original source. No PDF parsing, broad web research or unrestricted execution is available. The explicit manual search reads only LANGUAGE.md, CORDON-INF.md and CORDON-DATASET-01.md under docs.

Assistant mode uses deterministic routing, Nodus, bounded integer arithmetic, single-rule inference and source retrieval. Code generation is limited to a parsed arithmetic expression in a Cordon template. The isolated compile and run must match the independent calculation. Neural modes take the current prompt without tools or prior turns. They are unsuitable for dependable answers.

AKI checks the submitted request evidence. Governor authorizes the operation and MAR records the request digest. Ledger chains event hashes. Each restored snapshot is checked against its session key and the corresponding ledger events. A mismatch fails closed. These checks do not certify factual truth or protect against an administrator replacing all local files.

## Rebuild and verify

Use a separate fresh checkout on the same branch and a C++20 toolchain with OpenMP for the existing compiler backend. See [the migration inventory](LINEAGE.md). The new implementation is in Cordon. Do not replace the training executable in a live run. The server and product tests build from Git. Running a model requires external checkpoint files.

```bash
sh bootstrap/build.sh
build/cordon build core/contracts.cor core/ledger.cor core/nodus.cor core/aki.cor core/governor.cor core/mar.cor inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor one/one_rc5_data.cor dataset/cds_format.cor dataset/cds_import.cor dataset/cds_train.cor one/model01_inputs.cor one/model01_assist.cor one/v1/checkpoint.cor one/v1/state.cor one/v1/retrieve.cor one/v1/tools.cor tools/pandora_client.cor one/v1/pandora.cor tools/webgate_client.cor one/v1/webgate.cor one/v1/assistant.cor one/v1/view.cor one/v1/http.cor one/v1/server.cor -o build/cordon-one
build/cordon build core/contracts.cor core/ledger.cor core/nodus.cor core/aki.cor core/governor.cor core/mar.cor inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor one/one_rc5_data.cor dataset/cds_format.cor dataset/cds_import.cor dataset/cds_train.cor one/model01_inputs.cor one/model01_assist.cor one/v1/checkpoint.cor one/v1/state.cor one/v1/retrieve.cor one/v1/tools.cor tools/pandora_client.cor one/v1/pandora.cor tools/webgate_client.cor one/v1/webgate.cor one/v1/assistant.cor tests/v1_product.cor -o build/v1-test
build/cordon build inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor one/one_rc5_data.cor dataset/cds_format.cor dataset/cds_import.cor dataset/cds_train.cor one/model01_inputs.cor tests/model01_proofs.cor -o build/v1-strict
build/cordon build tests/v1_strings.cor -o build/v1-strings
build/cordon build runtime/tensor.cor runtime/lm.cor tools/compliance.cor -o build/compliance
build/cordon build core/contracts.cor core/ledger.cor core/nodus.cor core/aki.cor core/governor.cor core/mar.cor core/gaia.cor core/child.cor core/bus.cor core/budget.cor core/genome.cor core/lab.cor core/interop.cor tools/integrity.cor -o build/v1-integrity
build/v1-strings
build/v1-strict
build/v1-test
mkdir -p build/fixtures/build
(cd build/fixtures && ../v1-integrity)
build/compliance
```

For checkpoint and training tests, see [measurements and provenance](MEASUREMENTS.md).
