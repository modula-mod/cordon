#!/usr/bin/env python3
"""Round 2: more PD plays. STRICT verification: the expected title phrase AND
author surname must both appear in the first 5000 chars of the Gutenberg
file, otherwise the file is rejected and deleted."""
import hashlib, json, os, re, urllib.request
OUT = "/root/cordon-data-v2/raw"
CANDS = {
 3548: ("Plays Unpleasant", "Shaw", 1898, "dialogue"),
 4707: ("John Bull's Other Island", "Shaw", 1907, "dialogue"),
 3849: ("You Never Can Tell", "Shaw", 1899, "dialogue"),
 3069: ("The Doctor's Dilemma", "Shaw", 1906, "dialogue"),
 1254: ("Cyrano de Bergerac", "Rostand", 1897, "dialogue"),
 4039: ("Volpone", "Jonson", 1606, "dialogue"),
 779:  ("Doctor Faustus", "Marlowe", 1604, "dialogue"),
 5055: ("The Way of the World", "Congreve", 1700, "dialogue"),
 21335:("The Beaux' Stratagem", "Farquhar", 1707, "dialogue"),
 4728: ("All for Love", "Dryden", 1678, "dialogue"),
 25063:("The Beggar's Opera", "Gay", 1728, "dialogue"),
 4074: ("The Misanthrope", "Moliere", 1666, "dialogue"),
 6782: ("The Robbers", "Schiller", 1781, "dialogue"),
 14591:("Faust", "Goethe", 1808, "dialogue"),
 10671:("Miss Julie", "Strindberg", 1888, "dialogue"),
 8021: ("The Weavers", "Hauptmann", 1892, "dialogue"),
 12929:("The Power of Darkness", "Tolstoy", 1886, "dialogue"),
 38983:("A Month in the Country", "Turgenev", 1855, "dialogue"),
 1938: ("The Magistrate", "Pinero", 1885, "dialogue"),
 17427:("Trelawny of the 'Wells'", "Pinero", 1898, "dialogue"),
 8526: ("Engaged", "Gilbert", 1877, "dialogue"),
 3700: ("The Playboy of the Western World", "Synge", 1907, "dialogue"),
}
def fetch(pid):
    for url in (f"https://www.gutenberg.org/cache/epub/{pid}/pg{pid}.txt",
                f"https://www.gutenberg.org/files/{pid}/{pid}-8.txt",
                f"https://www.gutenberg.org/files/{pid}/{pid}.txt"):
        try:
            req = urllib.request.Request(url, headers={"User-Agent": "cordon-corpus-v2/1.0"})
            with urllib.request.urlopen(req, timeout=60) as r:
                return url, r.read().decode("utf-8", "replace")
        except Exception:
            continue
    return None, None
def clean(text):
    m = re.search(r"\*\*\* START OF (THE|THIS) PROJECT GUTENBERG EBOOK[^\n]*\n", text)
    if m: text = text[m.end():]
    m = re.search(r"\*\*\* END OF (THE|THIS) PROJECT GUTENBERG EBOOK", text)
    if m: text = text[:m.start()]
    return re.sub(r"\n{3,}", "\n\n", text.replace("\r\n", "\n")).strip() + "\n"
rows = []
for pid, (title, author, year, cat) in sorted(CANDS.items()):
    url, raw = fetch(pid)
    if raw is None:
        rows.append({"id": pid, "title": title, "status": "FETCH-FAILED"}); print(pid, "FETCH-FAILED", title); continue
    head = raw[:5000].lower()
    key = title.lower().replace("the ", "")[:14]
    ok = key in head and author.lower() in head
    if not ok:
        rows.append({"id": pid, "title": title, "status": "REJECTED-TITLE-MISMATCH",
                     "head": raw[:150].replace("\n", " ")})
        print(pid, "REJECTED", title, "| found:", raw[:120].replace("\n", " ")); continue
    body = clean(raw)
    path = os.path.join(OUT, f"pg{pid}.txt")
    open(path, "w").write(body)
    rows.append({"id": pid, "title": title, "author": author, "year": year, "category": cat,
                 "url": url, "clean_bytes": len(body.encode()),
                 "sha256": hashlib.sha256(body.encode()).hexdigest(), "status": "OK"})
    print(pid, "OK", len(body.encode()), title)
json.dump(rows, open("/root/cordon-data-v2/acquisition2.json", "w"), indent=1)
print("done")
