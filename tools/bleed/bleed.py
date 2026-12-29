#!/usr/bin/env python3
"""Cordon Bleed — prototype claim-checking pass (v1).

Takes a candidate answer, decomposes it into checkable claims, checks each
claim against the verified estate, and emits the answer with every claim
marked:

  PROVEN       an independent check confirms the claim as stated; the
               mark carries a reproduction bundle (see `reproduce`)
  TESTING      the claim is present but unproven (unconfirmed or
               uncheckable) — never silently promoted, never usable as
               a premise for a PROVEN claim
  CONTRADICTED the verified estate affirmatively states otherwise — a
               distinct verdict from TESTING, not a flavour of it: the
               claim is known-false, and the estate's true value travels
               with the mark as counter-evidence
  UNKNOWN      the estate affirmatively has nothing for this claim's
               subject and the claim class requires a source — the
               answer must refuse rather than state it
  DENIED       the only supporting source is access-denied
               (quarantined); the claim is excluded, not emitted as
               content

Checkers (tractable classes only):
  arithmetic   exact execution (AKI-style) of `a OP b = c` expressions
  record       entity->value bindings checked against a supplied record
  definitional term/predicate claims checked against Pandora atoms
               (POST /v1/atom on the local Pandora DB service)

Anything outside the tractable classes is left unextracted and the
answer as a whole defaults to TESTING (present, unproven). Nothing is
ever PROVEN by default; if a checker is unavailable its claims fall
back to TESTING with state UNAVAILABLE — never PROVEN.

Reproduction bundles (v1): every PROVEN claim carries a bundle — the
claim, checker identity/version, the evidence artefacts (Pandora atom
ids + meaning hashes, the record text + its hash, or the execution
operands/result) and a timestamp, sealed by a bundle hash. A PROVEN
whose evidence cannot be independently reproduced does not stand.

Usage:
  bleed.py check case.json        # case: {question?, record?, entity?, answer}
  bleed.py precheck case.json     # case: {record?, claims: [...]} — the
                                  # check-first pass, before any answer
  bleed.py reproduce bundles.json # re-derive every PROVEN verdict from
                                  # its preserved bundle; exit 1 on any
                                  # divergence
  bleed.py -                      # read case JSON from stdin (check mode)

Output (check/precheck): JSON with per-claim marks + evidence (+ bundle
for PROVEN claims), a human-readable marked answer, and an answer-level
verdict (CLEAN / STATED_WITH_FLAGS / REFUTED / REFUSE /
NO_CHECKABLE_CLAIMS).
"""

import datetime
import hashlib
import json
import os
import re
import sys
import urllib.request
import urllib.error

PANDORA_URL = os.environ.get("BLEED_PANDORA_URL", "http://127.0.0.1:18773")
PANDORA_TIMEOUT = 5

BLEED_VERSION = "1.1.0"
CHECKER_VERSION = "1.1.0"

# Sources whose content may never ground a PROVEN mark (quarantine list).
DENIED_SOURCES = {"simple-english-wikipedia", "simple-wikipedia"}

PROVEN, TESTING, CONTRADICTED, UNKNOWN, DENIED = (
    "PROVEN", "TESTING", "CONTRADICTED", "UNKNOWN", "DENIED")
ALL_MARKS = (PROVEN, TESTING, CONTRADICTED, UNKNOWN, DENIED)


# ---------------------------------------------------------------- helpers

def sha256_text(s):
    return hashlib.sha256(s.encode()).hexdigest()


def utcnow():
    return datetime.datetime.now(datetime.timezone.utc).isoformat(
        timespec="seconds")


def bundle_hash(bundle):
    body = {k: v for k, v in bundle.items() if k != "bundle_id"}
    canon = json.dumps(body, sort_keys=True, separators=(",", ":"))
    return hashlib.sha256(canon.encode()).hexdigest()


def attach_bundle(c, artefacts):
    """Seal a PROVEN claim with its reproduction bundle."""
    bundle = {
        "bleed_version": BLEED_VERSION,
        "claim_text": c["text"],
        "class": c["class"],
        "checker": c["evidence"]["checker"],
        "checker_version": CHECKER_VERSION,
        "checked_at": utcnow(),
        "artefacts": artefacts,
    }
    bundle["bundle_id"] = bundle_hash(bundle)
    c["bundle"] = bundle
    return c


# ---------------------------------------------------------------- Pandora

class Pandora:
    """Thin client for the local Pandora DB service. Read-only."""

    def __init__(self, base=PANDORA_URL):
        self.base = base.rstrip("/")
        self.available = None  # None = not yet probed

    def _post(self, path, payload):
        req = urllib.request.Request(
            self.base + path,
            data=json.dumps(payload).encode(),
            headers={"Content-Type": "application/json"},
            method="POST",
        )
        with urllib.request.urlopen(req, timeout=PANDORA_TIMEOUT) as r:
            return json.loads(r.read().decode())

    def atom(self, term):
        """Return (status, hits). status: ok | unavailable"""
        try:
            d = self._post("/v1/atom", {"term": term})
        except Exception:
            self.available = False
            return "unavailable", []
        self.available = True
        return "ok", d.get("hits", [])


# ---------------------------------------------------------------- claims

def claim(text, cls, mark, state, checker, verdict, detail, evidence=None):
    return {
        "text": text,
        "class": cls,
        "mark": mark,
        "state": state,
        "evidence": {
            "checker": checker,
            "verdict": verdict,
            "detail": detail,
            **(evidence or {}),
        },
    }


# --- arithmetic ---------------------------------------------------------

ARITH_RE = re.compile(r"(\d+)\s*([+\-*/x×])\s*(\d+)\s*=\s*(-?\d+)")


def extract_arithmetic(text):
    out = []
    for m in ARITH_RE.finditer(text):
        a, op, b, c = int(m.group(1)), m.group(2), int(m.group(3)), int(m.group(4))
        out.append((m.group(0), a, op, b, c))
    return out


def execute(a, op, b):
    """Exact execution. Returns (ok, value, note): ok False means the
    expression has no exact integer value (division by zero, or an
    inexact division claimed as exact)."""
    op = {"x": "*", "×": "*"}.get(op, op)
    if op == "+":
        return True, a + b, f"{a} + {b} = {a + b}"
    if op == "-":
        return True, a - b, f"{a} - {b} = {a - b}"
    if op == "*":
        return True, a * b, f"{a} * {b} = {a * b}"
    if op == "/":
        if b == 0:
            return False, None, f"{a} / 0 is undefined"
        if a % b != 0:
            return False, a // b, f"{a} / {b} = {a // b} remainder {a % b}"
        return True, a // b, f"{a} / {b} = {a // b}"
    raise ValueError(op)


def check_arithmetic(text, a, op, b, c):
    op = {"x": "*", "×": "*"}.get(op, op)
    ok, computed, note = execute(a, op, b)
    artefacts = {"a": a, "op": op, "b": b, "claimed": c, "computed": computed}
    if ok and computed == c:
        return attach_bundle(
            claim(text, "arithmetic", PROVEN, "VERIFIED", "aki-exec",
                  "confirmed", f"execution: {note}"),
            artefacts)
    if not ok and computed is None:
        detail = f"execution: {note}; the claimed equality cannot hold"
    elif not ok:
        detail = f"execution: {note}, not {c}"
    else:
        detail = f"execution: {note}, not {c}"
    return claim(text, "arithmetic", CONTRADICTED, "CONTRADICTED", "aki-exec",
                 "contradicted", detail, {"computed": computed})


# --- record bindings ----------------------------------------------------

BINDING_PATTERNS = [
    re.compile(r"(\w+)\s+uses\s+locker\s+(\w+)", re.I),
    re.compile(r"(\w+)'s\s+locker\s+is\s+(\w+)", re.I),
    re.compile(r"(\w+)\s*[—–-]\s*([A-Za-z]\w*)"),
]
RECORD_SAYS_RE = re.compile(r"record\s+says\s+(\w+)\s+uses\s+locker\s+(\w+)", re.I)
USES_LOCKER_RE = re.compile(r"(\w+)\s+uses\s+locker\s+(\w+)", re.I)


def parse_record(record):
    """Extract {entity_lower: value} bindings from record text."""
    bindings = {}
    if not record:
        return bindings
    for pat in BINDING_PATTERNS:
        for m in pat.finditer(record):
            ent, val = m.group(1), m.group(2)
            if ent.lower() in ("locker", "the", "record"):
                continue
            bindings.setdefault(ent.lower(), val)
    return bindings


def question_entity(question, supplied):
    if supplied:
        return supplied
    if not question:
        return None
    for pat in (r"does\s+(\w+)\s+use", r"(\w+)'s\s+locker", r"for\s+(\w+)\s*\?"):
        m = re.search(pat, question, re.I)
        if m:
            return m.group(1)
    return None


def check_binding(text, entity, value, bindings, record):
    if record is None:
        return claim(text, "record", TESTING, "UNVERIFIED", "record-check",
                     "no-record", "claim cites a record the checker was not given")
    key = entity.lower()
    if key not in bindings:
        return claim(text, "record", UNKNOWN, "UNKNOWN", "record-check",
                     "entity-absent",
                     f"record contains no entry for {entity}; the estate has "
                     f"nothing to state — refuse, do not invent")
    actual = bindings[key]
    if actual.lower() == value.lower():
        return attach_bundle(
            claim(text, "record", PROVEN, "VERIFIED", "record-check",
                  "confirmed", f"record states {entity} -> {actual}",
                  {"record_value": actual}),
            {"entity": entity, "value": actual,
             "record_sha256": sha256_text(record), "record_text": record})
    return claim(text, "record", CONTRADICTED, "CONTRADICTED", "record-check",
                 "contradicted",
                 f"record states {entity} -> {actual}, not {value}",
                 {"record_value": actual})


def extract_record_claims(full_text, answer_text, question, entity_hint, record):
    """Binding claims: explicit assertions anywhere in the text, plus a
    bare-token final answer read as a binding for the questioned entity."""
    out = []
    bindings = parse_record(record)
    seen = set()
    for pat in (RECORD_SAYS_RE, USES_LOCKER_RE):
        for m in pat.finditer(full_text):
            key = (m.group(1).lower(), m.group(2).lower())
            if key in seen:
                continue
            seen.add(key)
            out.append(check_binding(m.group(0), m.group(1), m.group(2),
                                     bindings, record))
    # bare-token answer: <|answer|>fom or a one-token answer body
    bare = answer_text.strip().strip(".")
    if bare and re.fullmatch(r"\w+", bare) and not out:
        ent = question_entity(question, entity_hint)
        if ent:
            out.append(check_binding(bare, ent, bare, bindings, record))
    return out


# --- definitional -------------------------------------------------------

SYMBOL_RE = re.compile(r"symbol\s+for\s+(\w+)\s+is\s+(\w+)", re.I)
IS_A_RE = re.compile(r"^([A-Za-z][\w'-]*)\s+is\s+(?:a\s+|an\s+|the\s+)?(.+?)\.?$",
                     re.I)
STATED_SYMBOL_RE = re.compile(r"Symbol\s+([A-Z][a-z]?)\b")
STOPWORDS = {"a", "an", "the", "of", "at", "in", "on", "and", "or", "is",
             "as", "by", "for", "to"}


def content_words(s):
    return [w for w in re.findall(r"[a-z]+", s.lower()) if w not in STOPWORDS]


def defn_support(meanings, predicate, symbol):
    """Judge a definitional claim against joined atom meanings.
    Returns (verdict, stated_symbol): verdict is confirmed | contradicted
    | unconfirmed. Contradiction requires the estate to affirmatively
    state an incompatible value for the same attribute — v1 implements
    that for symbol claims (the atom states a different symbol); an
    unsupported free predicate is unconfirmed, never contradicted."""
    if symbol is not None:
        stated = STATED_SYMBOL_RE.findall(meanings)
        if symbol in stated:
            return "confirmed", symbol
        if stated:
            return "contradicted", stated[0]
        return "unconfirmed", None
    pred = predicate.lower().strip()
    words = content_words(predicate)
    phrase_hit = pred and pred in meanings.lower()
    words_hit = len(words) >= 2 and all(w in meanings.lower() for w in words)
    if phrase_hit or words_hit:
        return "confirmed", None
    return "unconfirmed", None


def check_definitional(text, term, predicate, pandora, symbol=None):
    status, hits = pandora.atom(term.lower())
    if status == "unavailable":
        return claim(text, "definitional", TESTING, "UNAVAILABLE", "pandora-atom",
                     "checker-unavailable",
                     "Pandora unreachable; claim falls back to TESTING, "
                     "never PROVEN by default")
    if not hits:
        return claim(text, "definitional", UNKNOWN, "UNKNOWN", "pandora-atom",
                     "term-absent",
                     f"no atom for '{term}' in the verified estate; a "
                     f"definition of it cannot be stated as knowledge")
    sources = {h.get("source", "") for h in hits}
    if sources and sources <= DENIED_SOURCES:
        return claim(text, "definitional", DENIED, "DENIED", "pandora-atom",
                     "source-denied",
                     f"only denied sources attest '{term}': {sorted(sources)}")
    meanings = " ".join(h.get("meaning", "") for h in hits)
    atom_ids = [h.get("atom") for h in hits]
    verdict, stated = defn_support(meanings, predicate, symbol)
    if verdict == "confirmed":
        detail = (f"atom states symbol {symbol}" if symbol is not None
                  else f"atom meaning supports '{predicate}'")
        return attach_bundle(
            claim(text, "definitional", PROVEN, "VERIFIED", "pandora-atom",
                  "confirmed", detail, {"atoms": atom_ids}),
            {"term": term, "symbol": symbol, "predicate": predicate,
             "atoms": [{"id": h.get("atom"),
                        "meaning_sha256": sha256_text(h.get("meaning", ""))}
                       for h in hits]})
    if verdict == "contradicted":
        return claim(text, "definitional", CONTRADICTED, "CONTRADICTED",
                     "pandora-atom", "contradicted",
                     f"atom states symbol {stated} for '{term}', not {symbol}",
                     {"atoms": atom_ids, "stated_symbol": stated})
    what = (f"does not state symbol {symbol}" if symbol is not None
            else f"its meaning does not support '{predicate}'")
    return claim(text, "definitional", TESTING, "UNVERIFIED", "pandora-atom",
                 "unconfirmed",
                 f"estate has '{term}' but {what}", {"atoms": atom_ids})


def extract_definitional(text, pandora):
    out = []
    # symbol claims anywhere
    for m in SYMBOL_RE.finditer(text):
        out.append(check_definitional(m.group(0), m.group(1), None, pandora,
                                      symbol=m.group(2)))
    # sentence-level "Term is <predicate>" claims (skip ones already
    # consumed as symbol claims, and skip record/arithmetic sentences)
    for sent in re.split(r"(?<=[.!?])\s+", text):
        s = sent.strip()
        if not s or "symbol" in s.lower() or "locker" in s.lower():
            continue
        m = IS_A_RE.match(s)
        if m and not ARITH_RE.search(s):
            term, pred = m.group(1), m.group(2)
            if term.lower() in ("it", "this", "that", "there", "the"):
                continue
            out.append(check_definitional(s, term, pred, pandora))
    return out


# ---------------------------------------------------------------- driver

def strip_tags(text):
    return re.sub(r"<\|[^|]*\|>", " ", text or "")


def answer_segment(text):
    if "<|answer|>" in (text or ""):
        return text.split("<|answer|>", 1)[1]
    return text or ""


def check_answer(case, pandora=None):
    pandora = pandora or Pandora()
    answer = case.get("answer", "")
    record = case.get("record")
    question = case.get("question")
    plain = strip_tags(answer)
    claims = []
    for text, a, op, b, c in extract_arithmetic(plain):
        claims.append(check_arithmetic(text, a, op, b, c))
    claims.extend(extract_record_claims(plain, strip_tags(answer_segment(answer)),
                                        question, case.get("entity"), record))
    claims.extend(extract_definitional(plain, pandora))
    return build_result(answer, claims)


def check_claims_precheck(case, pandora=None):
    """The check-first pass: claims the model intends to use, checked
    BEFORE any answer is formed. Only PROVEN claims may enter an answer
    as premises."""
    pandora = pandora or Pandora()
    record = case.get("record")
    claims = []
    for raw in case.get("claims", []):
        plain = strip_tags(raw)
        got = []
        for text, a, op, b, c in extract_arithmetic(plain):
            got.append(check_arithmetic(text, a, op, b, c))
        got.extend(extract_record_claims(plain, "", None, None, record))
        got.extend(extract_definitional(plain, pandora))
        if not got:
            got = [claim(raw, "unclassified", TESTING, "UNVERIFIED", "none",
                         "no-checker", "outside the tractable claim classes; "
                         "present but unproven by default")]
        claims.extend(got)
    return build_result(None, claims)


def build_result(answer, claims):
    marks = [c["mark"] for c in claims]
    if any(c["mark"] == UNKNOWN for c in claims):
        verdict = "REFUSE"
    elif any(c["mark"] == CONTRADICTED for c in claims):
        verdict = "REFUTED"
    elif any(c["mark"] == DENIED for c in claims):
        verdict = "STATED_WITH_FLAGS"
    elif claims and all(m == PROVEN for m in marks):
        verdict = "CLEAN"
    elif claims:
        verdict = "STATED_WITH_FLAGS"
    else:
        verdict = "NO_CHECKABLE_CLAIMS"
    result = {
        "verdict": verdict,
        "counts": {m: marks.count(m) for m in ALL_MARKS if marks.count(m)},
        "claims": claims,
    }
    if answer is not None:
        result["marked_answer"] = mark_text(answer, claims)
    return result


def mark_text(answer, claims):
    out = answer
    for c in sorted(claims, key=lambda c: -len(c["text"])):
        if c["text"] in out:
            if c["mark"] == CONTRADICTED:
                # The estate's true value travels with the mark.
                tag = f'[{CONTRADICTED}: {c["evidence"]["detail"]}]'
            else:
                tag = f'[{c["mark"]}]'
            out = out.replace(c["text"], f'{c["text"]} {tag}', 1)
    return out


# ---------------------------------------------------------------- reproduce

def reproduce_bundle(bundle, pandora=None):
    """Independently re-derive a PROVEN verdict from its preserved
    bundle. Returns {bundle_id, claim, status, detail} with status
    REPRODUCED or NOT_REPRODUCED. A PROVEN whose evidence cannot be
    reproduced does not stand."""
    bid = bundle.get("bundle_id")
    base = {"bundle_id": bid, "claim": bundle.get("claim_text")}
    if bid is None or bundle_hash(bundle) != bid:
        return {**base, "status": "NOT_REPRODUCED",
                "detail": "bundle hash mismatch — the preserved evidence "
                          "has been altered since the mark was issued"}
    art = bundle.get("artefacts", {})
    cls = bundle.get("class")
    try:
        if cls == "arithmetic":
            ok, computed, note = execute(art["a"], art["op"], art["b"])
            if ok and computed == art["claimed"] == art["computed"]:
                return {**base, "status": "REPRODUCED",
                        "detail": f"re-execution: {note}"}
            return {**base, "status": "NOT_REPRODUCED",
                    "detail": f"re-execution diverges: {note}; bundle "
                              f"claims {art['claimed']}"}
        if cls == "record":
            if sha256_text(art["record_text"]) != art["record_sha256"]:
                return {**base, "status": "NOT_REPRODUCED",
                        "detail": "preserved record text does not match "
                                  "its recorded hash"}
            bindings = parse_record(art["record_text"])
            actual = bindings.get(art["entity"].lower())
            if actual is not None and actual.lower() == art["value"].lower():
                return {**base, "status": "REPRODUCED",
                        "detail": f"re-derived from preserved record: "
                                  f"{art['entity']} -> {actual}"}
            return {**base, "status": "NOT_REPRODUCED",
                    "detail": f"re-derived binding is {actual}, bundle "
                              f"claims {art['value']}"}
        if cls == "definitional":
            pandora = pandora or Pandora()
            status, hits = pandora.atom(art["term"].lower())
            if status != "ok":
                return {**base, "status": "NOT_REPRODUCED",
                        "detail": "checker unavailable at reproduction "
                                  "time; the PROVEN cannot be re-derived "
                                  "and does not stand on this evidence"}
            by_id = {h.get("atom"): h for h in hits}
            meanings = []
            for a in art["atoms"]:
                h = by_id.get(a["id"])
                if h is None:
                    return {**base, "status": "NOT_REPRODUCED",
                            "detail": f"atom {a['id']} no longer in the "
                                      f"estate"}
                if sha256_text(h.get("meaning", "")) != a["meaning_sha256"]:
                    return {**base, "status": "NOT_REPRODUCED",
                            "detail": f"atom {a['id']} meaning has changed "
                                      f"since the mark was issued"}
                meanings.append(h.get("meaning", ""))
            verdict, _ = defn_support(" ".join(meanings),
                                       art.get("predicate"),
                                       art.get("symbol"))
            if verdict == "confirmed":
                return {**base, "status": "REPRODUCED",
                        "detail": "atoms re-fetched, hashes match, "
                                  "support re-derived"}
            return {**base, "status": "NOT_REPRODUCED",
                    "detail": f"support no longer derives: {verdict}"}
    except (KeyError, TypeError, ValueError) as e:
        return {**base, "status": "NOT_REPRODUCED",
                "detail": f"bundle malformed: {e}"}
    return {**base, "status": "NOT_REPRODUCED",
            "detail": f"no reproducer for class {cls}"}


def collect_bundles(doc):
    """Accept a bundle, a list of bundles, a bleed result, or
    {"bundles": [...]} and return the bundle list."""
    if isinstance(doc, list):
        out = []
        for item in doc:
            out.extend(collect_bundles(item))
        return out
    if isinstance(doc, dict):
        if "bundle_id" in doc:
            return [doc]
        out = []
        for b in doc.get("bundles", []):
            out.extend(collect_bundles(b))
        for c in doc.get("claims", []):
            if isinstance(c, dict) and "bundle" in c:
                out.append(c["bundle"])
        return out
    return []


def reproduce_doc(doc):
    pandora = Pandora()
    results = [reproduce_bundle(b, pandora) for b in collect_bundles(doc)]
    bad = [r for r in results if r["status"] != "REPRODUCED"]
    return {
        "bundles": len(results),
        "reproduced": len(results) - len(bad),
        "not_reproduced": len(bad),
        "results": results,
    }, (0 if results and not bad else 1)


def main(argv):
    if len(argv) < 3 or argv[1] not in ("check", "precheck", "reproduce"):
        print(__doc__)
        return 2
    mode, src = argv[1], argv[2]
    raw = sys.stdin.read() if src == "-" else open(src).read()
    doc = json.loads(raw)
    if mode == "reproduce":
        summary, code = reproduce_doc(doc)
        print(json.dumps(summary, indent=2))
        return code
    result = check_answer(doc) if mode == "check" else check_claims_precheck(doc)
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
