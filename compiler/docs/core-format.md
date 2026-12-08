# Core file format

Status: placeholder
Owner: M7 (proofs and the core file)

The core file records typed, checked program facts that a proof or a
separate verification run consumes. Its on-disk format is still open.

What the spec already fixes:

- `spec/rules.md` §D.3 (laws, contracts, satisfactions and their checking)
  and the proof-facing rows of `spec/language.md` Annex A.
- `spec/modules-and-tooling.md` §5: content hashes for anything embedded in
  or referenced by a core file use SHA-256.
- `spec/language.md` §15.2: diagnostics carry stable codes, so a core-file
  reader reports them the same way the compiler does.

M7 decides the format (text or binary), its versioning and the reader. The
writer is only added once the reader is specified.
