#!/usr/bin/env python3
"""Round 3: more PD plays + dialogue-rich novels. STRICT: expected title
phrase AND author surname must appear in the first 5000 chars."""
import hashlib, json, os, re, urllib.request
OUT = "/root/cordon-data-v2/raw"
CANDS = {
 854: ("A Woman of No Importance", "Wilde", 1893, "dialogue"),
 42704:("Salome", "Wilde", 1891, "dialogue"),
 3344: ("Saint Joan", "Shaw", 1923, "dialogue"),
 4751: ("Peer Gynt", "Ibsen", 1867, "dialogue"),
 12148:("The Wild Duck", "Ibsen", 1884, "dialogue"),
 1755: ("Uncle Vanya", "Chekhov", 1898, "dialogue"),
 24761:("The Rivals", "Sheridan", 1775, "dialogue"),
 3820: ("Nathan the Wise", "Lessing", 1779, "dialogue"),
 599:  ("Vanity Fair", "Thackeray", 1848, "dialogue-fiction"),
 145:  ("Middlemarch", "Eliot", 1872, "dialogue-fiction"),
 308:  ("Three Men in a Boat", "Jerome", 1889, "dialogue-fiction"),
 102:  ("Pudd'nhead Wilson", "Twain", 1894, "dialogue-fiction"),
 600:  ("The Man Who Was Thursday", "Chesterton", 1908, "dialogue-fiction"),
 394:  ("Cranford", "Gaskell", 1853, "dialogue-fiction"),
 4275: ("Wives and Daughters", "Gaskell", 1866, "dialogue-fiction"),
 3409: ("Barchester Towers", "Trollope", 1857, "dialogue-fiction"),
 5231: ("The Way We Live Now", "Trollope", 1875, "dialogue-fiction"),
 2874: ("Washington Square", "James", 1880, "dialogue-fiction"),
 4517: ("Ethan Frome", "Wharton", 1911, "dialogue-fiction"),
 1546: ("The Rise of Silas Lapham", "Howells", 1885, "dialogue-fiction"),
 5658: ("Lord Jim", "Conrad", 1900, "dialogue-fiction"),
 20203:("Nostromo", "Conrad", 1904, "dialogue-fiction"),
 974:  ("The Secret Agent", "Conrad", 1907, "dialogue-fiction"),
 4597: ("Martin Eden", "London", 1909, "dialogue-fiction"),
 910:  ("White Fang", "London", 1906, "dialogue-fiction"),
 73:   ("The Red Badge of Courage", "Crane", 1895, "dialogue-fiction"),
 2615: ("The Old Wives' Tale", "Bennett", 1908, "dialogue-fiction"),
 2158: ("The Man of Property", "Galsworthy", 1906, "dialogue-fiction"),
 7469: ("Daniel Deronda", "Eliot", 1876, "dialogue-fiction"),
 550:  ("Silas Marner", "Eliot", 1861, "dialogue-fiction"),
 14342:("No Name", "Collins", 1862, "dialogue-fiction"),
 3155: ("She", "Haggard", 1887, "dialogue-fiction"),
 2166: ("King Solomon's Mines", "Haggard", 1885, "dialogue-fiction"),
 609:  ("The Master of Ballantrae", "Stevenson", 1889, "dialogue-fiction"),
 421:  ("Kidnapped", "Stevenson", 1886, "dialogue-fiction"),
 9654: ("The Innocence of Father Brown", "Chesterton", 1911, "dialogue-fiction"),
 1025: ("The Diary of a Nobody", "Grossmith", 1892, "dialogue-fiction"),
 95:   ("The Prisoner of Zenda", "Hope", 1894, "dialogue-fiction"),
 86:   ("A Connecticut Yankee in King Arthur's Court", "Twain", 1889, "dialogue-fiction"),
 1837: ("The Prince and the Pauper", "Twain", 1881, "dialogue-fiction"),
 3939: ("Vice Versa", "Anstey", 1882, "dialogue-fiction"),
 3166: ("Doctor Thorne", "Trollope", 1858, "dialogue-fiction"),
 8976: ("Felix Holt", "Eliot", 1866, "dialogue-fiction"),
 6688: ("The Mill on the Floss", "Eliot", 1860, "dialogue-fiction"),
 30486:("Shirley", "Bronte", 1849, "dialogue-fiction"),
 2152: ("Mary Barton", "Gaskell", 1848, "dialogue-fiction"),
 110:  ("Tess of the d'Urbervilles", "Hardy", 1891, "dialogue-fiction"),
 143:  ("The Mayor of Casterbridge", "Hardy", 1886, "dialogue-fiction"),
 4671: ("New Grub Street", "Gissing", 1891, "dialogue-fiction"),
 139:  ("The Lost World", "Doyle", 1912, "dialogue-fiction"),
 2097: ("The Sign of the Four", "Doyle", 1890, "dialogue-fiction"),
 432:  ("The Portrait of a Lady", "James", 1881, "dialogue-fiction"),
 208:  ("Daisy Miller", "James", 1878, "dialogue-fiction"),
 541:  ("The Age of Innocence", "Wharton", 1920, "dialogue-fiction"),
 2689: ("The Octopus", "Norris", 1901, "dialogue-fiction"),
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
    key = title.lower().replace("the ", "")[:16]
    ok = key in head and author.lower() in head
    if not ok:
        rows.append({"id": pid, "title": title, "status": "REJECTED-TITLE-MISMATCH", "head": raw[:150].replace("\n", " ")})
        print(pid, "REJECTED", title); continue
    body = clean(raw)
    open(os.path.join(OUT, f"pg{pid}.txt"), "w").write(body)
    rows.append({"id": pid, "title": title, "author": author, "year": year, "category": cat,
                 "url": url, "clean_bytes": len(body.encode()),
                 "sha256": hashlib.sha256(body.encode()).hexdigest(), "status": "OK"})
    print(pid, "OK", len(body.encode()), title)
json.dump(rows, open("/root/cordon-data-v2/acquisition3.json", "w"), indent=1)
print("done")
