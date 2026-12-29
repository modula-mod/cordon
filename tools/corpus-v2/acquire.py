#!/usr/bin/env python3
"""Corpus v2 acquisition: Project Gutenberg public-domain texts NOT in the
library-v2 manifest and NOT in the older english-library prepared set.
Strips Gutenberg header/footer, era-labels, hashes. Licence basis: author
died >= 70 years ago / pre-1929 publication -> public domain (Gutenberg's
own licence header is also recorded per file)."""
import hashlib, json, os, re, sys, urllib.request

OUT = "/root/cordon-data-v2/raw"
os.makedirs(OUT, exist_ok=True)

# id -> (expected title substring, author, year, category)
CANDIDATES = {
 885:  ("An Ideal Husband", "Oscar Wilde", 1895, "dialogue"),
 1098: ("Mrs Warren's Profession", "George Bernard Shaw", 1898, "dialogue"),
 3328: ("Man and Superman", "George Bernard Shaw", 1903, "dialogue"),
 3329: ("Caesar and Cleopatra", "George Bernard Shaw", 1901, "dialogue"),
 3543: ("Heartbreak House", "George Bernard Shaw", 1919, "dialogue"),
 4616: ("The Devil's Disciple", "George Bernard Shaw", 1897, "dialogue"),
 2446: ("An Enemy of the People", "Henrik Ibsen", 1882, "dialogue"),
 4093: ("Hedda Gabler", "Henrik Ibsen", 1890, "dialogue"),
 10741:("The School for Scandal", "Richard Brinsley Sheridan", 1777, "dialogue"),
 383:  ("She Stoops to Conquer", "Oliver Goldsmith", 1773, "dialogue"),
 3735: ("The Inspector-General", "Nikolai Gogol", 1836, "dialogue"),
 2232: ("The Duchess of Malfi", "John Webster", 1614, "dialogue"),
 201:  ("Flatland", "Edwin A. Abbott", 1884, "reasoning"),
 16713:("Amusements in Mathematics", "Henry Ernest Dudeney", 1917, "reasoning"),
 15114:("An Investigation of the Laws of Thought", "George Boole", 1854, "reasoning"),
}
EXCLUDE_EXISTING = set("""1 5 18 19 21 26 147 155 205 236 246 269 284 503 507 540 575 583 731 732 790 815 844 944 969 1004 1039 1041 1228 1408 1468 1595 1754 1858 1906 2084 2199 2300 2542 2776 2781 2931 3090 3253 3435 3600 3618 3688 3825 4200 4276 4583 4724 4763 5018 5116 5891 5998 6322 7014 7254 7439 7986 8121 9182 9662 10636 10681 11224 12242 13916 14241 14474 14517 14565 15537 16623 16643 17037 17366 17684 23684 27942 27943 28696 32250 32571 33093 33224 33504 33757 34123 34901 35698 39655 42078 54300 56989 57333 59755 60908 66812 66813 68662 29765 10 1023 105 1080 1184 120 1232 1322 135 1399 1497 158 16 161 1727 1952 1998 209 219 23 244 2554 2591 2600 2680 28054 2852 3207 33 3300 36 408 4300 4363 45 47 514 55 580 6130 62 730 7370 74 76 766 786 996""".split())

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
    text = text.replace("\r\n", "\n")
    text = re.sub(r"\n{3,}", "\n\n", text)
    return text.strip() + "\n"

rows = []
for pid, (title, author, year, cat) in sorted(CANDIDATES.items()):
    if str(pid) in EXCLUDE_EXISTING:
        rows.append({"id": pid, "status": "SKIPPED-ALREADY-IN-LIBRARY"}); continue
    url, raw = fetch(pid)
    if raw is None:
        rows.append({"id": pid, "title": title, "status": "FETCH-FAILED"}); continue
    head = raw[:3000]
    title_ok = title.split(":")[0].lower()[:20] in head.lower() or title.split()[0].lower() in head.lower()
    body = clean(raw)
    sha = hashlib.sha256(body.encode()).hexdigest()
    path = os.path.join(OUT, f"pg{pid}.txt")
    with open(path, "w") as f: f.write(body)
    rows.append({"id": pid, "title": title, "author": author, "year": year,
                 "category": cat, "url": url, "title_check": title_ok,
                 "raw_bytes": len(raw.encode()), "clean_bytes": len(body.encode()),
                 "sha256": sha, "status": "OK" if title_ok and len(body) > 20000 else "CHECK",
                 "head": head[:200].replace("\n", " ")})
    print(pid, rows[-1]["status"], rows[-1]["clean_bytes"], title)
with open("/root/cordon-data-v2/acquisition.json", "w") as f:
    json.dump(rows, f, indent=1)
print("done")
