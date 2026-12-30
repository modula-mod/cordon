# INDEPENDENT AUDIT — launcher AppArmor profile

Date: 2026-12-30 (verification performed live, 00:21 UTC)
Auditor: independent subagent reviewer (did not write the profile;
verified every claim against the live system with read-only commands)
Artefact: /etc/apparmor.d/seal-unshare — profile "seal-unshare",
attached to /srv/cordon-one/seal/bin/unshare
Note on provenance: the auditor's own write of this file was blocked
mid-task by a tooling failure; its findings were delivered in its
completion report and are recorded here by the builder WITHOUT
alteration of substance. Sections marked ADDENDUM are the builder's,
not the auditor's.

## Verified facts (auditor, live on the VPS)

1. Profile loaded as claimed. The on-disk profile (1,301 bytes,
   root:root 0644) matches the text submitted for audit verbatim.
   aa-status lists seal-unshare among the loaded profiles in
   unconfined mode; /sys/kernel/security/apparmor/profiles shows
   "seal-unshare (unconfined)". apparmor_parser -Q parses it cleanly.
2. No local widening at audit time: /etc/apparmor.d/local/seal-unshare
   did not exist; the local/ directory is root-owned 0755. (See
   finding F3 — the builder has since removed the include line.)
3. Global sysctl unchanged: kernel.apparmor_restrict_unprivileged_userns
   = 1, confirmed by the auditor independently.
4. The binary: /srv/cordon-one/seal/bin/unshare is root:root 0755,
   no ACLs beyond standard permissions, byte-identical to
   /usr/bin/unshare (both 43,624 bytes, sha256
   b1c4c685b5b3967076692dc0525894bf975b2b743284374ab591fd326f373043,
   cmp identical, different inodes — a copy, not a hardlink). Every
   directory in the path was root:root 0755 at audit time.
5. Replaceability at audit time: as cordon-serve, test -w on the
   binary, bin/ and seal/ all returned NO — the serving account
   cannot replace or modify the profiled binary. test -x returned
   YES on both unshare paths (world-executable — see finding F1).
6. Functional spot-checks run by the auditor as cordon-serve:
   - /usr/bin/unshare --user --map-root-user /bin/true -> exit 1,
     "unshare: write failed /proc/self/uid_map: Operation not
     permitted" — denied, as claimed.
   - /srv/cordon-one/seal/bin/unshare (same args) -> exit 0 —
     succeeds, as claimed.
   - /proc/self/attr/current under the dedicated launcher reads
     "seal-unshare (unconfined)" — attachment and the unconfined
     flag confirmed in effect.

## Per-line findings (auditor)

- abi <abi/4.0>, / include <tunables/global>: standard preamble; no
  permission granted by these lines themselves.
- Profile header (path attachment + flags=(unconfined)): the header
  comment's semantics are accurate. Once the launcher is exec'd, it
  and everything it execs that has no profile of its own run
  unconfined by AppArmor; confinement of the serving account comes
  from its uid, filesystem permissions and the read-only bind mount.
  A child exec'ing a DIFFERENT path that carries its own AppArmor
  profile transitions to that profile under normal exec rules;
  children with no profile remain under "seal-unshare (unconfined)".
  This is broader than a hypothetical enforce-mode profile carrying
  only the userns rule, but it is the documented Ubuntu pattern for
  unprivileged-userns wrappers.
- The "userns," rule: the operative grant — the one permission the
  kernel's AppArmor check requires before an unprivileged process
  under this profile may create a user namespace. Minimum for the
  stated purpose.
- The local-include line ("include if exists <local/seal-unshare>"):
  the only non-minimal element. Inert today (the file does not
  exist) but a silent future-widening vector: any root write there
  extends the profile on reload. Low risk (root-only write), worth
  recording. (Builder: removed in response — see Addendum.)

## Findings against / beyond the design (auditor)

F1 (main concern) — PATH-BASED, NOT UID-BASED. The profile attaches
by path, and at audit time the binary and all parent directories
were world-executable (0755). Nothing in the profile restricts WHICH
uid may exec it: any local unprivileged user — not just cordon-serve
— could exec that path and gain unprivileged user-namespace
creation, opting out of the sysctl restriction the profile exists to
scope around. Severity: moderate on a multi-user/multi-service VPS
(user-namespace creation is the standard first step in several
kernel local-privilege-escalation chains; Ubuntu restricted it for
exactly this reason); low if cordon-serve were the only
unprivileged account. No mitigation was present in the profile
itself; a mitigation would need directory permissions (e.g. 0710
root:cordon-serve on bin/) or an AppArmor owner/uid condition.
(Builder: mitigated via directory permissions — see Addendum.)

F2 — flags=(unconfined) breadth: as analysed above; inherent to the
documented pattern, recorded so the grant is understood as
"userns for this path, AppArmor-unconfined thereafter", not as a
narrow capability sandbox.

F3 — local-include widening vector: see per-line findings.

## Auditor's overall verdict (as reported)

On the evidence gathered, nothing found is a hard deployment blocker
IF the any-local-user-can-exec issue (F1) is accepted or mitigated
via directory permissions; that acceptance decision belongs to
Andrei/the builder. Two verification gaps remained open at the end
of the auditor's pass: the copy-of-binary-at-another-path spot-check
was not run by the auditor, and the enumeration of other
unprivileged accounts was not finished. (Builder: the copy-path
check was run by the builder — see Addendum.)

---

## ADDENDUM — builder's response and completion (2026-12-30)

A1. F1 mitigated. /srv/cordon-one/seal/bin is now root:cordon-serve
0710 and the launcher binary root:cordon-serve 0750: only root and
the cordon-serve group can traverse or exec. Post-mitigation tests:
- as cordon-serve: dedicated launcher userns -> exit 0 (works);
- as nobody: exec of the dedicated launcher -> Permission denied;
  directory listing -> Permission denied;
- as cordon-serve: /usr/bin/unshare userns -> still denied.

A2. F3 closed. The "include if exists <local/seal-unshare>" line was
removed from /etc/apparmor.d/seal-unshare and the profile reloaded;
aa-status still lists seal-unshare. The profile as deployed is the
text in tools/seal/seal-unshare.apparmor in this repo.

A3. Copy-path spot-check (auditor's open gap), run by the builder:
a byte-identical copy of the launcher at /tmp/unshare-copy, exec'd
as cordon-serve with --user --map-root-user, FAILED with
"write failed /proc/self/uid_map: Operation not permitted"
(exit 1). The profile is path-bound as designed; the copy was
deleted after the check.

A4. Enumeration note: the accounts able to exec the launcher are
now exactly root and members of group cordon-serve (which contains
only the cordon-serve user), by filesystem permission, independent
of AppArmor.
