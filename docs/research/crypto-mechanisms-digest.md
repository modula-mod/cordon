# Cryptocurrency / Blockchain Mechanisms — Research Digest

Scope: mechanism level only. No prices, no trading, no investment claims. Each section: definition, guarantees, non-guarantees, sources. Researched 2026-12-29.

---

## 1. Hash-linked append-only ledgers (hash chains)

**Definition.** A sequence of records where each record's hash is computed over its own canonical content plus the previous record's hash — `H_n = H(payload_n || H_{n-1})` — starting from a fixed genesis value. "Append-only" is the write discipline on top: new records are only added at the tail; corrections are new superseding records, never in-place edits. The construction descends from Schneier & Kelsey's secure logging and Crosby & Wallach's tamper-evident logging work.

**Guarantees**
- Tamper-evidence for edit, delete, insert, and reorder in the interior: changing any byte of record *n* changes `H_n`, which breaks the `prev_hash` link stored in / computed for every later record. A verifier who re-walks the chain, or who holds a previously trusted head hash, detects the break and can localise it to the first failing record.
- One trusted head hash (32 bytes for SHA-256) commits to the entire history before it — provided the verifier actually holds that head from a channel the attacker cannot rewrite.
- Cheap: one hash per record; verification is a linear walk (this linear cost is exactly what Merkle trees, §2, improve on).

**Non-guarantees**
- Not tamper-*proof*, only tamper-*evident* — and only against a verifier who kept an independent copy of a later head. Whoever holds the whole chain (and any signing key used to seal it) can regenerate a fully self-consistent chain from any chosen prefix; the chain alone cannot distinguish the regenerated history from the original.
- Tail truncation is invisible to the chain itself: deleting the last *k* records leaves a shorter, perfectly valid chain. Detecting it requires an externally recorded head / sequence count.
- Proves nothing about *when* records were written (a chain can be generated yesterday and backfilled) and nothing about whether the payloads are *true* — garbage in, immutably chained garbage.
- No authorship: an unkeyed hash chain binds content, not identity. Authorship needs a signature (§3); time needs an external anchor (§5).

**Sources**
- Crosby & Wallach, *Efficient Data Structures for Tamper-Evident Logging* (USENIX Security 2009) — hash-chain logs, forward integrity, the untrusted-logger / forking model: https://static.usenix.org/event/sec09/tech/slides/crosby.pdf
- Zatona, *Tamper-Evident Audit Logs: Hash Chains, Merkle Trees, and External Anchoring* — level-by-level comparison of what each mechanism proves and does not protect against: https://zatona.dev/blog/tamper-evident-audit-logs
- YinkoShield, *Append-only hash-linked ledgers — structure and storage semantics* — edit/delete/reorder detection, tail-truncation non-detection: https://www.yinkoshield.com/knowledge-center/evidence-architecture/append-only-ledger-structure/

---

## 2. Merkle trees and inclusion proofs

**Definition.** A binary hash tree over an ordered list of items: each leaf is `H(0x00 || item)` and each interior node is `H(0x01 || left || right)` (the RFC 6962 / Certificate Transparency construction; the `0x00`/`0x01` prefixes are domain separation preventing leaf/node second-preimage confusion). Pairwise hashing repeats until one 32-byte root remains, which commits to the whole ordered list. An *inclusion proof* (audit path) for one leaf is the set of sibling hashes on the path from that leaf to the root.

**Guarantees**
- Proof size and verification cost are `O(log2 N)` hashes: ~20 sibling hashes (~640 bytes) for a tree of one million leaves. The verifier needs only the item, its index, the proof, and a trusted root — never the other items.
- A verified proof establishes that this exact item, at this exact position, is in the list committed to by that root — assuming the hash function is collision-resistant. Forging a proof for an item not in the tree would require breaking that assumption.
- *Consistency proofs* (also `O(log N)`, RFC 6962 §2.1.2) prove a later root is an append-only extension of an earlier root — i.e. the earlier list is an exact prefix of the later one.

**Non-guarantees**
- A proof is only as good as the root it is checked against: if the root itself is not obtained from a trusted source (signed, anchored, or witnessed), a prover can build a fresh tree containing anything and prove inclusion in *that*.
- Inclusion proves membership and position, not truth, authorship, or time of the item.
- A bare Merkle root does not prove non-membership, completeness of the list, or that the list the prover shows you is the only list (split-view / fork attacks require gossip, witnesses, or anchoring of roots to detect).
- Construction details matter: schemes that duplicate the odd leaf (Bitcoin's original) have had malleability issues (CVE-2012-2459); RFC 6962-style promotion of unpaired nodes plus committing to tree size avoids that class.

**Sources**
- RFC 6962, *Certificate Transparency*, §2.1 — the normative Merkle tree, audit path, and consistency proof definitions: https://rfc.akl.run/rfc6962
- RFC 6962 full text (PDF mirror): http://ftp.funet.fi/rfc/rfc6962.txt.pdf
- Laoutaris, *Merkle Trees: One Hash That Commits to Everything* — worked RFC 6962 construction and proof verification: https://laoutaris.cc/blog/merkle_tree_guide/

---

## 3. Digital signatures (Ed25519 / ECDSA) vs MACs (HMAC)

**Definition.** A *digital signature* uses an asymmetric key pair: the holder of the private key signs a message; anyone with the public key verifies. Ed25519 (EdDSA over Curve25519, RFC 8032) uses 32-byte public keys and 64-byte signatures, with deterministic nonce generation; ECDSA (e.g. over secp256k1 or P-256) is the older elliptic-curve scheme, sensitive to nonce reuse. A *MAC* (e.g. HMAC-SHA-256, RFC 2104 construction) uses one shared secret key: the same key both produces and verifies the tag.

**Guarantees**
- Signatures: integrity (any change to the signed bytes fails verification), origin authentication relative to the key (only the private-key holder could have produced it), and **public verifiability** — a verifier needs no secret and gains no signing capability by verifying.
- Signatures therefore support technical **non-repudiation**: because the verifier could not have forged the signature, the signer cannot plausibly deny it to a third party — conditional on the private key actually having remained under the signer's control and on the public key being reliably bound to an identity (certificate, pinned key, fingerprint checked out of band).
- MACs: integrity and authenticity *within the group sharing the secret*, at much lower computational cost.

**Non-guarantees**
- A MAC gives **no non-repudiation and no third-party verifiability**: every holder of the shared secret can produce indistinguishable tags, so a valid HMAC proves only "someone with the key made this" — useless for attributing a record to one specific party in front of an auditor.
- A signature proves a *key* signed, not a *person*: the key-to-identity binding is external to the cryptography. It also proves nothing about when signing happened (no trusted time), and nothing if the private key was stolen or the signed encoding was ambiguous/non-canonical.
- Neither primitive encrypts anything: signed / MACed data remains fully readable.

**Sources**
- RouteHarden, *Digital signatures* — "what signatures buy that MACs do not": public verifiability, origin authentication, non-repudiation; Ed25519 per RFC 8032: https://routeharden.com/blog/digital-signatures
- *What Is a Digital Signature? What It Proves and Doesn't* — FIPS 186-5 framing, including the limits (key ≠ person, non-repudiation conditional on key control): https://notholy.com/en/blog/what-is-a-digital-signature
- Laoutaris, *Ed25519 Signatures* — RFC 8032 parameters and verification against the RFC test vectors: https://laoutaris.cc/blog/ed25519_guide/

---

## 4. Content addressing (hash-identified data)

**Definition.** Data is named by a cryptographic hash of its content rather than by its location: `address = H(data)`. IPFS's CID (Content Identifier) is the standardised form — a self-describing identifier bundling the hash function (multihash), the content codec (multicodec), and the digest. Large objects are chunked into a Merkle DAG whose root CID commits to all chunks; git objects are the same idea in a version-control setting.

**Guarantees**
- Self-certifying integrity: any copy, from any source, can be verified by re-hashing it and comparing to the address. The serving party does not need to be trusted for integrity.
- Deduplication for free: identical content (under identical encoding/chunking parameters) yields the identical address, so it is naturally stored once.
- Immutability of reference: an address always denotes exactly one byte sequence; if the content changes, the address changes. Links built on CIDs cannot silently start pointing at different content.

**Non-guarantees**
- No availability: an address guarantees verifiability, not existence. If no node stores/pins the content, the CID resolves to nothing. Content addressing is an integrity scheme, not a storage or persistence scheme.
- No authorship, time, or truth: a CID says what the bytes are, not who made them, when, or whether they are correct.
- No mutability or naming: "the latest version" needs a separate mutable-pointer layer (e.g. IPNS — a signed pointer from a key to a CID), which reintroduces a key-holder to trust.
- The address depends on encoding choices: chunk size, codec, and DAG layout change the CID for the same logical file, so CIDs are only comparable under a shared parameter profile.

**Sources**
- IPFS Docs, *Content Identifiers (CIDs)* — CID construction, multihash/multicodec, why a CID is not a plain file hash: https://docs.ipfs.tech/concepts/content-addressing/
- IPFS Docs, *How IPFS works* — content addressing vs location addressing, Merkle DAG representation: https://docs.ipfs.tech/concepts/how-ipfs-works/

---

## 5. Timestamping / anchoring external data into a chain

**Definition.** Anchoring commits a hash of external data into a system whose history is hard to rewrite, so the hash's existence at that point becomes independently checkable later. Two families: (a) a trusted Time-Stamp Authority under RFC 3161 signs a token binding `hash(data)` to a time; (b) OpenTimestamps-style blockchain anchoring — a calendar server aggregates many submitted digests into a Merkle tree and commits the root in a single Bitcoin transaction (typically via `OP_RETURN`), giving each digest a proof path from the data, through the tree, to a block header.

**Guarantees**
- **Existence-before-a-time**: the exact bytes hashing to that digest existed no later than the anchor time (block time, within the chain's timestamp tolerance — for Bitcoin, on the order of an hour or two; or the TSA's attested time for RFC 3161).
- **Integrity since anchoring**: data presented later either hashes to the anchored digest (unchanged) or it does not (changed). Verification is recomputation — redo the hash path and compare against the block header / verify the TSA token — and needs no trust in the calendar/service that assembled the proof (a calendar can withhold or delay a proof, but cannot forge one).
- Privacy of content: only the digest leaves the client (OpenTimestamps additionally mixes in a random nonce), so anchoring reveals nothing about the data itself — for short/guessable inputs, salt before hashing, or the digest is brute-forceable by guessing.

**Non-guarantees**
- Proves existence *no later than* T — never creation *at* T, and never a lower bound: the data may be far older than the anchor.
- Proves nothing about authorship or ownership: anyone can anchor anyone's hash; the anchor contains no identity. Standing behind the data requires a signature (§3) in addition.
- Proves nothing about truth, originality, priority, or legal rights: anchoring a document does not show its claims are correct, that the anchorer wrote it, or that nobody had it earlier.
- An unanchored hash chain head (§1) gains from anchoring exactly the thing it lacks — an external time and a head the operator cannot regenerate — but anchoring a *head* only timestamps the history up to that head, and only as presented at anchor time.

**Sources**
- RFC 3161, *Internet X.509 PKI Time-Stamp Protocol (TSP)* — the TSA model: "proof that a datum existed before a particular time", hash-only submission, signed tokens: https://ftp.nic.ad.jp/rfc/inline-errata/rfc3161.html
- Wikipedia, *OpenTimestamps* — "a timestamp is a proof that some data *d* existed prior to a certain point in time"; Merkle aggregation into Bitcoin transactions: https://en.wikipedia.org/wiki/OpenTimestamps
- Papex, *What a Bitcoin timestamp proves about a file* — the proves / does-not-prove table (no authorship, no correctness, no priority): https://papex.org/blog/what-a-bitcoin-timestamp-proves

---

## 6. Consensus mechanisms

**Definition / the problem it solves.** Consensus is the set of rules by which multiple independent writers, none of whom is in charge and some of whom may be faulty or malicious (Byzantine), agree on one ordered history of state transitions — classically framed as the Byzantine Generals Problem (Lamport, Shostak & Pease, 1982) and implemented as state-machine replication. In *open* (permissionless) systems there is an additional problem: identities are free, so "one identity, one vote" is Sybil-attacked by anyone minting thousands of identities; proof-of-work and proof-of-stake are Sybil-resistance mechanisms that weight influence by a scarce resource (computation, bonded capital) instead of by identity. In *closed* systems with a known validator set, classical BFT (PBFT and descendants, tolerating `f` Byzantine faults with `3f+1` replicas) gets agreement by signed quorum votes, and Sybil resistance comes from membership control rather than resource expenditure.

**When a single operator does NOT need it.** Consensus buys agreement *among mutually distrusting writers*. If a system has exactly one authoritative writer — one operator whose records everyone already treats as the source of truth — there is no multi-writer disagreement to resolve and no Sybil problem to resist: a sequence number assigned by that operator orders the records, a signature by that operator attributes them, and a hash chain plus external anchoring (§§1, 5) makes later rewriting detectable by third parties. Adding consensus there adds cost, latency, and operational complexity while changing the trust model not at all, because the verifiers' trust still terminates at the same single operator's key. Consensus becomes necessary only when the design requirement is that *no single party* can decide the history — multiple independent writers, censorship resistance against the operator, or a shared asset (e.g. money) that must not be double-spent without a trusted bookkeeper. Absent that requirement, "blockchain consensus" in a single-operator provenance system is machinery without a problem to solve.

**Sources**
- *The Consensus Problem* (RGT Lab, *The Statistics of Blockchain for Public Health*) — Byzantine agreement, state-machine replication, and why open membership creates the Sybil problem: https://blockchain.rgtlab.org/01-consensus-problem.html
- *BFT in Blockchains vs BFT Everywhere Else* — the permissioned/permissionless divide: known membership makes Sybil resistance free; open membership forces proof-of-resource: https://cloudstreet-dev.github.io/The-Agony-of-Consensus-Algorithms/ch13-bft-blockchains-vs-everything-else.html

---

## 7. Token mechanics (issuance, transfer, supply)

**Definition.** A token is a ledger of balances maintained by a program (on Ethereum, a smart contract implementing EIP-20/ERC-20): `totalSupply()` reports units in existence, `balanceOf(addr)` reads the balance table, `transfer` / `transferFrom` debit one address and credit another (with `approve` / `allowance` letting a third party spend on an owner's behalf), and `Transfer` / `Approval` events log movements. *Issuance* (minting) is whatever contract rule creates new units — a fixed allocation at deployment, an owner-only mint function, or a programmatic schedule; *burning* is the symmetric destruction. The standard specifies the interface only: supply policy, mint authority, and economics are entirely the issuer's contract code.

**Guarantees**
- Within that ledger's own rules: balances cannot go negative, transfers conserve units (except explicit mint/burn), and every movement is a recorded, auditable event. If the ledger is a public chain, those properties are enforced by consensus (§6) rather than by the issuer's say-so.

**Non-guarantees**
- A token unit represents nothing by itself: no claim on an asset, no truth about the off-chain world, no identity. Scarcity is a property of the contract code and its admin keys, not of physics — an upgradeable or owner-mintable contract can inflate supply at will.
- Transfer finality, censorship resistance, and double-spend protection are inherited from the underlying chain, not from the token standard.

**Why most of this is irrelevant to a provenance / anchoring use case.** Provenance needs three things: *this data existed* (hash, §4), *unchanged since a time* (anchoring, §5), and *attributable to a key* (signature, §3). None of those requires a balance table, a transferable unit, an allowance mechanism, or a supply schedule. Tokens solve the problem of *scarce, transferable, double-spend-resistant units among distrusting holders* — a problem a provenance system does not have: a provenance record is not spent when it is read, is not diminished when copied, and gains nothing from being transferable. Bolting a token onto anchoring adds issuance policy, admin-key risk, and market noise while contributing no additional proof property; the anchor transaction on a public chain, if one is used at all, needs only enough of the chain's native asset to pay the transaction fee.

**Sources**
- EIP-20, *Token Standard* (Vogelsteller & Buterin, 2015; Final) — the six functions and two events; "basic functionality to transfer tokens, as well as allow tokens to be approved so they can be spent by another on-chain third party": https://eips.ethlib.cn/EIPS/eip-20
- DF Research Data Services, *ERC-20: The Fungible Token Standard* — balance mapping, mint/burn as supply changes, allowance mechanics: https://dfrds.com/blog/erc-20-the-fungible-token-standard

---

## 8. Smart-contract-style deterministic rule execution

**Definition.** A smart contract (term: Szabo, 1994) is a program stored on a replicated ledger and executed by the network's virtual machine (e.g. the EVM) whenever a transaction calls it. Execution must be *deterministic*: given the same starting state and inputs, every node re-executes the same code and must derive the identical result, or the nodes cannot agree on the new state. Determinism is enforced by sandboxing (no network, filesystem, local clock, or true randomness — external facts arrive only as agreed inputs or via oracle services) and by metering computation (gas) so execution always terminates at a bounded cost. NIST's definition, as quoted in reference works: code and data deployed through cryptographically signed transactions, executed by the network's nodes, all of which must derive the same results, recorded on the ledger.

**Guarantees**
- Neutral, identical enforcement: once deployed, the code applies its rules the same way to every caller; no operator can selectively apply, waive, or quietly edit the rules for one case (code is immutable by default — upgradeability exists only where deliberately designed in, e.g. proxy patterns).
- Composability and atomicity: multiple contract calls in one transaction succeed together or revert together, and contracts can call each other under the same deterministic rules.
- Public auditability of the rules themselves: the code that will execute is inspectable before anyone relies on it.

**Non-guarantees**
- Correctness: deterministic execution means the code does exactly what it says, including its bugs — immutability then makes bugs hard to fix (the 2016 DAO exploit is the canonical case). "Executed as written" is not "written correctly".
- No knowledge of the off-chain world: a contract cannot verify that a real-world event happened; it can only react to data fed to it, so any rule about external facts inherits the trustworthiness of its oracle/input signer.
- No confidentiality by default on public chains, and no legal meaning by itself: code execution is not a legal agreement unless a legal framework says so.

**Where it adds value vs plain signed records.** A signed record (§3) is evidence: it proves a key attested to specific bytes, and a human or an off-chain program later interprets and enforces whatever the record implies. Deterministic on-chain execution is worth its cost when enforcement itself must be neutral and automatic among parties who do not trust each other or a common operator — escrow that releases on agreed conditions, multi-party state machines, rules that must execute even if the original author disappears or turns hostile. Where one operator is already the trusted enforcer — the normal case for provenance, audit logs, and governance records — the same rules can run as ordinary deterministic code off-chain, with inputs and outputs hash-chained and signed: every property a verifier can check (who attested, what the rule was, what it produced) is preserved, and what is given up (neutral execution by strangers) was never needed. Rule *execution* only needs a consensus network when the *executor* must not be trustable.

**Sources**
- ethereum.org, *Smart contracts* — "programs stored on the blockchain that follow 'if this then that' logic, guaranteed to execute according to the rules defined by its code"; deterministic execution as the main benefit: https://ethereum.org/smart-contracts/
- IEEE Technology Navigator, *Smart contracts* — Szabo 1994 origin; EVM execution identical on every node; gas as the termination/compensation mechanism: https://technav.ieee.org/topic/smart-contracts/
- Edgepedia, *Smart contract* — NIST definition (signed deployment, all nodes derive the same result, results recorded on-chain) and property summary: https://www.edgepedia.org/smart-contract

---

## Mechanism map (one-line summary)

| Need | Minimal mechanism | Not needed |
|---|---|---|
| Detect edits to a history | Hash chain (§1), or Merkle tree for large sets (§2) | Consensus, tokens |
| Prove one record is in a set, cheaply | Merkle inclusion proof against a trusted root (§2) | Full ledger replication |
| Attribute a record to a party, publicly verifiable | Digital signature (§3) | HMAC (no third-party proof) |
| Name data so any copy is verifiable | Content addressing (§4) | A registry / location server |
| Prove data existed by a time, against the operator too | External anchor of a hash / chain head (§5) | Putting the data itself on a chain |
| Agree history among distrusting co-writers | Consensus (§6) | — only when that is the actual requirement |
| Scarce transferable units, no double-spend | Tokens on a consensus ledger (§7) | — irrelevant to provenance |
| Neutral automatic enforcement among distrusting parties | Smart contracts (§8) | — signed records suffice under a trusted operator |
