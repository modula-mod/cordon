#!/usr/bin/env python3
"""Cordon Bleed — prototype claim-checking pass (v0).

Takes a candidate answer, decomposes it into checkable claims, checks each
claim against the verified estate, and emits the answer with every claim
marked:

  PROVEN   an independent check confirms the claim as stated
  TESTING  the claim is present but unproven (unconfirmed, contradicted,
           or uncheckable) — never silently promoted, never usable as a
           premise for a PROVEN claim
  UNKNOWN  the estate affirmatively has nothing for this claim's subject
           and the claim class requires a source — the answer must refuse
           rather than state it
  DENIED   the only supporting source is access-denied (quarantined);
           the claim is excluded, not emitted as content

Checkers (v0, tractable classes only):
  arithmetic   exact execution (AKI-style) of `a OP b = c` expressions
  record       entity->value bindings checked against a supplied record
  definitional term/predicate claims checked against Pandora atoms
               (POST /v1/atom on the local Pandora DB service)

Anything outside the tractable classes is left unextracted in v0 and the
answer as a whole defaults to TESTING (present, unproven). Nothing is
ever PROVEN by default; if a checker is unavailable its claims fall back
to TESTING with state UNAVAILABLE — never PROVEN.

Usage:
  bleed.py check case.json        # case: {question?, record?, entity?, answer}
  bleed.py precheck case.json     # case: {record?, claims: [...]} — the
                                  # check-first pass, before any answer
  bleed.py -                      # read case JSON from stdin

Output: JSON with per-claim marks + evidence, a human-readable marked
answer, and an answer-level verdict (CLEAN / STATED_WITH_FLAGS / REFUSE /
NO_CHECKABLE_CLAIMS).
"""

import json
import os
import re
import sys
import urllib.request
import urllib.error

PANDORA_URL = os.environ.get("BLEED_PANDORA_URL", "http://127.0.0.1:18773")
PANDORA_TIMEOUT = 5

# Sources whose content may never ground a PROVEN mark (quarantine list).
DENIED_SOURCES = {"simple-english-wikipedia", "simple-wikipedia"}

PROVEN, TESTING, UNKNOWN, DENIED = "PROVEN", "TESTING", "UNKNOWN", "DENIED"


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


def check_arithmetic(text, a, op, b, c):
    op = {"x": "*", "×": "*"}.get(op, op)
    if op == "+":
        computed = a + b
    elif op == "-":
        computed = a - b
    elif op == "*":
        computed = a * b
    elif op == "/":
        if b == 0:
            return claim(text, "arithmetic", TESTING, "UNVERIFIED", "aki-exec",
                         "contradicted", "division by zero in claimed expression")
        if a % b == 0 and a // b == c:
            return claim(text, "arithmetic", PROVEN, "VERIFIED", "aki-exec",
                         "confirmed", f"execution: {a} {op} {b} = {c}")
        return claim(text, "arithmetic", TESTING, "UNVERIFIED", "aki-exec",
                     "contradicted",
                     f"execution: {a} / {b} = {a // b} remainder {a % b}, not {c}",
                     {"computed": a // b})
    if computed == c:
        return claim(text, "arithmetic", PROVEN, "VERIFIED", "aki-exec",
                     "confirmed", f"execution: {a} {op} {b} = {c}")
    return claim(text, "arithmetic", TESTING, "UNVERIFIED", "aki-exec",
                 "contradicted", f"execution: {a} {op} {b} = {computed}, not {c}",
                 {"computed": computed})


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


def check_binding(text, entity, value, bindings, record_supplied):
    if not record_supplied:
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
        return claim(text, "record", PROVEN, "VERIFIED", "record-check",
                     "confirmed", f"record states {entity} -> {actual}",
                     {"record_value": actual})
    return claim(text, "record", TESTING, "UNVERIFIED", "record-check",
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
                                     bindings, record is not None))
    # bare-token answer: <|answer|>fom or a one-token answer body
    bare = answer_text.strip().strip(".")
    if bare and re.fullmatch(r"\w+", bare) and not out:
        ent = question_entity(question, entity_hint)
        if ent:
            out.append(check_binding(bare, ent, bare, bindings, record is not None))
    return out


# --- definitional -------------------------------------------------------

SYMBOL_RE = re.compile(r"symbol\s+for\s+(\w+)\s+is\s+(\w+)", re.I)
IS_A_RE = re.compile(r"^([A-Za-z][\w'-]*)\s+is\s+(?:a\s+|an\s+|the\s+)?(.+?)\.?$",
                     re.I)
STOPWORDS = {"a", "an", "the", "of", "at", "in", "on", "and", "or", "is",
             "as", "by", "for", "to"}


def content_words(s):
    return [w for w in re.findall(r"[a-z]+", s.lower()) if w not in STOPWORDS]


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
    if symbol is not None:
        if re.search(r"Symbol\s+" + re.escape(symbol) + r"\b", meanings):
            return claim(text, "definitional", PROVEN, "VERIFIED", "pandora-atom",
                         "confirmed", f"atom states symbol {symbol}",
                         {"atoms": atom_ids})
        return claim(text, "definitional", TESTING, "UNVERIFIED", "pandora-atom",
                     "unconfirmed",
                     f"estate has '{term}' but does not state symbol {symbol}",
                     {"atoms": atom_ids})
    pred = predicate.lower().strip()
    words = content_words(predicate)
    phrase_hit = pred and pred in meanings.lower()
    words_hit = len(words) >= 2 and all(w in meanings.lower() for w in words)
    if phrase_hit or words_hit:
        return claim(text, "definitional", PROVEN, "VERIFIED", "pandora-atom",
                     "confirmed",
                     f"atom meaning supports '{predicate}'",
                     {"atoms": atom_ids})
    return claim(text, "definitional", TESTING, "UNVERIFIED", "pandora-atom",
                 "unconfirmed",
                 f"estate has '{term}' but its meaning does not support "
                 f"'{predicate}'", {"atoms": atom_ids})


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
        "counts": {m: marks.count(m) for m in (PROVEN, TESTING, UNKNOWN, DENIED)
                   if marks.count(m)},
        "claims": claims,
    }
    if answer is not None:
        result["marked_answer"] = mark_text(answer, claims)
    return result


def mark_text(answer, claims):
    out = answer
    for c in sorted(claims, key=lambda c: -len(c["text"])):
        if c["text"] in out:
            out = out.replace(c["text"], f'{c["text"]} [{c["mark"]}]', 1)
    return out


def main(argv):
    if len(argv) < 3 or argv[1] not in ("check", "precheck"):
        print(__doc__)
        return 2
    mode, src = argv[1], argv[2]
    raw = sys.stdin.read() if src == "-" else open(src).read()
    case = json.loads(raw)
    result = check_answer(case) if mode == "check" else check_claims_precheck(case)
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
