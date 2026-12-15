# Spec issues

Every point where the specification is silent, ambiguous or contradicts
itself, and where the compiler had to make a choice, is recorded here. The
entry states what the spec says, what was implemented, and who decided it.
An entry that the spec later settles is kept and marked `resolved`, with the
decision-log row that settles it.

Entry format:

```
## SI-nnn. Title

Status: open | decided YYYY-MM-DD | resolved by Qnnn

Spec: file and section the issue comes from.

Reading implemented: what the compiler does.

Open: what the spec still has to say (for an open entry).
```

## SI-001. JSON shapes of `notes` and `fix`

Status: open

Spec: `spec/modules-and-tooling.md` §3 gives `"notes": [...]` and
`"fix": null` only; `spec/language.md` §15.1 says a diagnostic gives a fix
"where possible".

Reading implemented: a note is `{"message": "...", "span": {"file": "...",
"line": L, "col": C}}`. A fix is one replacement
`{"message": "...", "span": {...}, "end": {"line": L, "col": C},
"replacement": "..."}`; `span` is the start of the replaced range and `end`
its end. A multi-edit fix is not representable.

Open: the spec fixes neither the note object nor whether a fix may carry
several edits.

## SI-002. JSON for lints

Status: decided 2026-12-07

Spec: `spec/modules-and-tooling.md` §3 says a diagnostic has
`"code": "E001"`, but lints are "named warnings without codes".

Reading implemented: a lint record has `"code": null` and
`"lint": "NAME"`.

## SI-003. Lint set and defaults

Status: resolved by Q192, Q194

Spec: `spec/modules-and-tooling.md` §3 lists `implicit_drop` (`note`),
`unused_scope_result` (`warn`), `unwaited_child` (`warn`) and
`unreachable_code` (`warn`).

Reading implemented: M0 ships the first three in `base/lint.h`; the
`unreachable_code` row is added by the milestone that can detect it.

## SI-004. Trap line format

Status: open

Spec: `spec/language.md` §14.4 shows
`cat.sc:41:20: trap: index out of bounds` (Q172) and, a few lines later,
`cat.sc:41:20: trap: index 7 out of range for length 4` (Q160). Both are
examples.

Reading implemented: the trap line is `FILE:LINE:COL: trap: KIND...`; the
conformance runner matches `KIND` as a prefix, and takes "the exit status of
`abort`" as 134 under `sh` on Linux. Tests do not pin `LINE`/`COL`.

Open: the exact message per trap kind needs one normative list.

## SI-005. Severity of a `deny` lint and `--lint` syntax

Status: decided 2026-12-07

Spec: `spec/modules-and-tooling.md` §3 gives the four levels and
`--lint NAME=LEVEL`.

Reading implemented: `deny` produces severity error and affects the exit
status; `allow` drops the diagnostic; with repeated `--lint` for one name
the last wins; `--lint=NAME=LEVEL` is not accepted.

## SI-006. Diagnostic output channel and exit codes

Status: decided 2026-12-07

Spec: silent on both.

Reading implemented (confirmed by the user): human-form diagnostics on
stderr; `--json` writes NDJSON to stdout; exit 0 (no errors), 1 (at least
one error, including a denied lint), 2 (usage or I/O failure). One function
in the pipeline selects the stream.

## SI-007. Long-form explanations

Status: open

Spec: `spec/language.md` §15.1 says each code has a long-form explanation
that the tool can print, but no flag is named.

Reading implemented: none yet; `--explain Ennn` would be the natural
spelling.

## SI-008. `--version` format

Status: decided 2026-12-07

Spec: not specified.

Reading implemented: `safec 0.1.0`, one line, exit 0.

## SI-009. Annex A numbering

Status: open

Spec: `spec/language.md` Annex A. Rows Q14 to Q17 and Q159 are absent: the
table has 200 `Q<n>` rows (Q1–Q205) plus `Q-P1`..`Q-P3`, 203 in all.

Reading implemented: `make qcheck` treats the rows present in the table as
the universe to cover. Named rows (`G.4.x`, `OI-n`, `TI`, `DYN`, ...) are
not tracked.

Open: whether the missing IDs are deliberate gaps or a lost row.

## SI-010. E604 and E605 both describe a misplaced splice

Status: decided 2026-12-11

Spec: `spec/language.md` §15.2 defines E604 as "splice `$name` whose name is
not a parameter or `const` of the enclosing `comptime fn`" and E605 as "quote of the
wrong syntax category for its declared refinement". §3.5 (Q152) adds that an
element of a sequence splice that does not parse in the list position's
category is E605 "naming the element's index".

Reading implemented: the two codes are disjoint by *cause*, not by *position*.

- **E604** is about the **name**: a `$name` that does not resolve to a
  parameter or `const` of the enclosing `comptime fn`, whatever the category. A
  splice outside a quote is also E604 (there is no enclosing quote, so no name
  can resolve).
- **E605** is about the **syntax**: the token run a splice stands for (or the
  quote body itself) does not parse in the category the *context* requires.
  The message names the required category, and for a sequence splice the
  element index.

So an item-position `$x` is E605 when `x` is a bound name and its tokens are
not an item; it is E604 when `x` is not bound at all. The position never
decides between them; the name resolution does.

Open: nothing; recorded so `e04`, `e20` and any later expansion work apply one
rule instead of rediscovering the ambiguity per task.

## SI-011. A type splice cannot be written yet

Status: open

Spec: `spec/grammar.md` type positions accept `$name`; `spec/language.md` §3.5
says a spliced type keeps the name resolution of where its tokens were
written.

Reading implemented: `quote { $T }` in a type position reports E605, because
M1's type parser (`parse_type.c`) has no `$name` production: a `$` in type
position ends the type. `quote { u32 }` parses normally, so the quote machinery
itself is fine; only the type grammar is short.

Consequence: type splices work only where a *value* expression is expected, and
`comptime fn id(T: type) -> quote { $T }` style macros cannot be expressed.

Open: either `parse_type.c` gains a `$name` production producing the existing
`NK_SPLICE` node (the honest fix, and it makes `ty_elab` handle the node it
already knows), or M2e's plan formally defers type splices to a later
milestone. Recorded after two independent task reports (`e02`, `e03`) hit it.
