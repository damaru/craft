# Proposal: `comptime fn`, with `macro` and `theorem` as surface heads

Status: **Adopted** (2026-12-13; ISS-217, adopted with ISS-219)

Affects: `spec/grammar.md` §1.4 (contextual words), §2.3 (`fn_decl`, `macro_decl`), §2.4
(`theorem_decl`, from `spec/proposals/theorem.md`); `spec/language.md` §1.4 (contextual
words), §1.5 (the `@` paragraph), §3.1 (the declaration form and intrinsic declarations),
§3.2 (the definition of a macro), §3.5 (splices, result kinds, item expansion), §9.8
(compile-time functions), §9.9 (proof defs), §15 (E112, E116, E117, E604); `spec/rules.md`
B.2, C.1, D.1 (wording only); the prototype/compiler lexer, parser and printers; the
`macro_decl` production and every `comptime fn` in the spec, the book and the compiler.

Source: Zig (`comptime` is its only such keyword, applied to parameters, expressions, locals
and blocks — never to a `fn` head), C++ `constexpr`/`consteval`, Rust `const fn` and
`macro_rules!`, Lean 4 `theorem`, C `#define`, Bend (`comptime fn` proof defs). The cross-language
measurement is in `research-docs/metaprogramming-survey.md` §9.

## Problem

The compile-time function is the only declaration in SafeC whose head is not a word:

```
comptime fn twice(x: i32) -> i32 { return quote { $x + $x }; }
```

Three problems, in increasing order of force:

1. **`@` is used for the opposite elsewhere.** Zig builtins are `@sizeOf`, Julia macros are
   called `@name`, Java and Kotlin annotations are `@Annotation`, C# uses `@` for verbatim
   identifiers, Rust uses attributes, Python uses decorators. SafeC is the only surveyed
   language that puts `@` on the *definition* side of a macro (`research-docs/
   metaprogramming-survey.md` §9.4, finding 3).
2. **The declaration is invisible to search and to the reader.** `comptime fn twice` cannot be found
   with `grep "fn twice"`, and the head says nothing about what the declaration is; the
   spec's own prose calls it a "compile-time function" 32 times in `language.md` alone, but
   the syntax never says so.
3. **Two domains have no surface head.** A proof def is a compile-time function whose result
   is `prop`, and a macro is a compile-time function whose call is replaced; both are
   written today as `comptime fn`, and the reader has to read `-> R` to learn which one it is.
   `spec/proposals/theorem.md` already proposes a head for the first domain (`theorem`).
   This proposal supplies the canonical spelling and the second head, so all three are
   consistent.

## Design

### The canonical form

`comptime fn` replaces `comptime fn` as the canonical declaration of a compile-time function:

```
comptime fn twice(x: i32) -> i32 { return quote { $x + $x }; }     // user code
comptime fn kind_of(T: type) -> TypeKind;                          // intrinsic, compiler units
```

`comptime` is a **contextual word** (`spec/language.md` §1.4): an ordinary identifier
everywhere except in a function declaration, immediately before `fn` (after an optional
`pub`). It is not reserved, so no existing identifier breaks, and `comptime_type_args` (a
pragma name) is a different, unrelated contextual word.

The canonical form keeps every property of `comptime fn`: it is an ordinary function declaration
with a name, parameters, a signature and a body; calls are written `twice(21)` with no
marker; `vis` applies; the `;` form is an intrinsic declaration, legal only in a
compiler-provided unit (E116 elsewhere); rest parameters (`name: ...C`) are allowed only
here (E117). `unsafe` remains unavailable, as it is on `comptime fn` today.

### Three heads, one mechanism

| Head | Domain | Result type | Body is | Desugars to |
|---|---|---|---|---|
| `comptime fn` | canonical; all three | anything: refined `token` (`expr`, `stmt`, `decl`, `pattern`, `block`), `type`, `prop`, or a value (`i32`, `str`, `[]u8`, ...) | the ordinary compile-time language, or proof terms when the result is `prop` | itself |
| `macro` | expansion | anything **except** `prop` | the ordinary compile-time language | `comptime fn` |
| `theorem` | propositions | a proposition (`prop`) | proof terms only (C.1, C.2) | `law f(...) -> P by proof;` + `comptime fn f(...) -> P { body }` |

The mechanism is unchanged: one compile-time function, run by the interpreter when the
result is not a `prop` and checked by the checker when it is. The two short heads are
**surface syntax only** — `judge`, the core file, the report and every rule in
`spec/rules.md` see the canonical form and never the word.

`macro` is therefore a *checked synonym*: it differs from the canonical form in exactly one
way, the rejection of `-> prop`, so a reader can rely on `macro` naming an expansion.
`theorem` differs in two ways: the result must be a proposition, and it declares the
obligation (`law`) as well as the evidence.

`macro` and `theorem` split the domains that `comptime fn` used to serve with one spelling:

- **expansion** — syntax (`token` and its refinements), types (`-> type`) and values
  (`-> i32`, `-> str`, `-> []u8`). A macro is a function whose call is replaced by its
  result. C's `#define` is the precedent that value macros count as macros; the compiler
  already replaces the call in every one of these cases (measured: `forty(1)` becomes
  `(lit 42)`, `sq(7)` becomes `(lit 49)`, `twice(21)` becomes `(lit 21) + (lit 21)`).
- **propositions** — a proof def, checked and never run.

### Grammar (`spec/grammar.md`)

```
fn_decl       = vis [ "comptime" ] "fn" ident fn_sig ( block | ";" ) ;

macro_decl    = vis "macro" ident "(" [ param_list ] ")" "->" type block ;

theorem_decl  = vis "theorem" ident "(" [ param_list ] ")" "->" prop_expr
                [ "by" discharge ] ( ";" | block ) ;

(* With "comptime", the signature is the restricted one of today's comptime fn: no "unsafe",
   no where_clause and no contract clauses. E114 for any of them. *)
```

The old production is deleted:

```
macro_decl    = vis "fn" "@" ident "(" [ param_list ] ")" "->" type ( block | ";" ) ;
```

`comptime` in `fn_decl` is not a general modifier: the parser accepts it only in that
position, and a second one is a syntax error. `comptime` and `unsafe` are mutually exclusive:
a compile-time function's body has no unsafe operations (C.5/Q-P1 for a `prop` result; the
interpreter's subset otherwise). `macro` keeps the old production's restricted signature
(no `where` clause, no contracts), which is why it is written with `param_list` rather than
`fn_sig`.

### Rules

1. **One mechanism.** All three heads declare a compile-time function. There is no second
   metaprogramming subsystem; §3.2's "no separate macro form" is preserved in its substantive
   sense, and restated below.
2. **`macro` may not return `prop`.** `macro f(...) -> prop` is E112, naming `theorem`. A
   proof def is not an expansion: the checker consumes it, nothing is replaced.
3. **`theorem` must return a proposition.** Its result position is `prop_expr`, as in
   `law`, so `theorem f(...) -> i32` is a parse error.
4. **Sugar requires a body.** `macro f(...) -> R;` is not accepted: a body-less macro is an
   intrinsic, and intrinsics are canonical-only (`comptime fn f(...) -> R;` in a
   compiler-provided unit, E116 elsewhere). `theorem f(...) -> P;` is accepted and is the
   obligation form — open with no mode, or with an explicit `by mode` — because an
   obligation with no evidence is a legitimate declaration (`spec/proposals/theorem.md`
   Rule 2).
5. **`comptime fn ... -> prop` stays legal.** It is the canonical proof-def form and requires
   a matching `law` in the unit (C.1). `theorem` supplies the pair.
6. **Dispatch does not change.** The result type decides what happens to a call: a refined
   `token`, `type` or value is spliced; `prop` is a proof term. The heads make the common
   cases explicit without changing the rule.
7. **Names.** A name is either run-time or compile-time in one scope (§3.2). A law and its
   proof def share one name; nothing else does.
8. **`@` leaves the language.** The §1.5 paragraph defining it is deleted, `E112` is
   repurposed (below), and no token of the language is `@`.

### What `macro` covers

The head names the *domain*, not the result kind; the `->` names the result:

```
macro twice(x: expr) -> expr   { return quote { $x + $x }; }        // syntax
macro add(a: expr, b: expr) -> expr { return quote { $a + $b }; }  // syntax, two arguments
macro Vec(T: type) -> type    { return ...; }                      // a type constructor
macro forty(x: i32) -> i32    { return 42; }                       // a value
macro make_const() -> decl    { return quote { pub const N: i32 = 4; }; }  // items
```

This is the reading that makes `macro` accurate for the corpus: in `compiler/std`, 25
compile-time declarations exist and only two (`assert`, `static_assert`) return `token`; the
rest return `str(static)`, `type`, `bool`, `usize`, `[]u8`, `Option(token)`, `TypeKind`,
`Cat` and so on. Under "macro = one result category" the word would misname the majority;
under "macro = a function whose call is replaced" it is correct for all of them. The
compiler-provided units keep the canonical form (`comptime fn ...;`), not the sugar.

## Worked examples

Canonical and sugar, the same function:

```
comptime fn twice(x: i32) -> i32 { return quote { $x + $x }; }

macro twice(x: i32) -> i32 { return quote { $x + $x }; }           // same declaration
```

A theorem and its desugar (unchanged proof rules):

```
theorem count_down_zero(n: u32) -> eq(u32, count_down(n), 0) {
    match n {
        0       => { return refl(); }
        default => { return count_down_zero(n - 1); }
    }
}
```

becomes

```
law count_down_zero(n: u32) -> eq(u32, count_down(n), 0) by proof;

comptime fn count_down_zero(n: u32) -> eq(u32, count_down(n), 0) {
    match n {
        0       => { return refl(); }
        default => { return count_down_zero(n - 1); }
    }
}
```

An intrinsic in a compiler-provided unit:

```
comptime fn kind_of(T: type) -> TypeKind;
```

## What does not change

- **Semantics.** Expansion, hygiene, safety context, the fuel budget, refined `token`
  categories, `quote`/`$`, `when`, item-level `decl` expansion, E605–E607 — all unchanged.
  Only E112 (repurposed), E116, E117 and E604 change, and only in wording or scope.
- **Proofs.** `spec/rules.md` B.1–B.9, C.1–C.6, D.1–D.3, erasure, statuses, the gate,
  `judge` and the core file are untouched.
- **The report and the interface.** No new status, no new record field; `safec --dump-sci`
  is unaffected.
- **Generics.** A `comptime fn` is not a generic function and still cannot be instantiated
  (§9.8, Q99). Generic functions keep their compile-time parameters.
- **Contextual words elsewhere.** `typeof`, `vec`, `mask`, `requirement`, `satisfy`, `law`,
  `theorem` and the pragma names are unaffected.

## What changes in the spec

| File | Edit |
|---|---|
| `spec/language.md` §1.4 | add `comptime`, `macro` (and `theorem` from theorem.md) to the contextual-word list, each with its recognised position |
| `spec/language.md` §1.5 | delete the `@` paragraph; retitle to "Literals and `$`" |
| `spec/language.md` §3.1 | replace `comptime fn name` with `comptime fn name`; add the `macro`/`theorem` heads and their domains; the intrinsic rule |
| `spec/language.md` §3.2 | rewrite the definition: "A macro is a compile-time function whose call is replaced by its result; a theorem is a compile-time function checked against a proposition. There is one mechanism and two surface heads." |
| `spec/language.md` §3.5 | `comptime fn` → `comptime fn`; splice rule and E604 text (below) |
| `spec/language.md` §9.8, §9.9 | `comptime fn` → `comptime fn`; proof-def wording |
| `spec/language.md` §15 | E112 repurposed, E116 and E117 text |
| `spec/grammar.md` §1.4, §2.3 | contextual words; `fn_decl` gains `comptime`; `macro_decl` becomes the sugar head; delete the `@` production |
| `spec/rules.md` B.2, C.1, D.1 | wording only: the canonical proof def is `comptime fn ... -> prop` |
| `spec/proposals/theorem.md` | its desugar target becomes `comptime fn`, not `comptime fn` |
| book ch09 (compile-time functions), ch10, ch10.1 (proofs) | examples and the mental model |
| `experiments/prototype/src/parser.c`, `ast.c`; `compiler/src/*` | accept the new heads; print `comptime fn` in `--dump-hir` and `--dump-expanded` |

### Diagnostics

| Code | Today | Proposed |
|---|---|---|
| E112 | "`@` outside a `comptime fn` definition" | "a surface head outside the declaration position its form allows, or with a result type of the wrong domain: `comptime` not before `fn` at item start, `macro` not at item start, `macro ... -> prop` (use `theorem`), `theorem` with a non-proposition result; the diagnostic names the canonical form" |
| E116 | intrinsic `fn`/`comptime fn` with `;` outside a compiler-provided unit | intrinsic `fn`/`comptime fn` with `;` outside a compiler-provided unit; a body-less `macro` names this rule and the canonical form |
| E117 | rest parameter not in a `comptime fn` | rest parameter not in a `comptime fn` |
| E604 | "splice `$name` is not a parameter or `const` of the enclosing `comptime fn`" | "... of the enclosing `comptime fn`" |

`meta.token_kind` is unaffected: `comptime`, `macro` and `theorem` are contextual words and
lex as `Ident`; the `Punct` use of `@` disappears with the sigil.

## Migration

Measured declaration spellings (`comptime fn name`): **758** — `spec/` 330, `book/` 42,
`compiler/` 386. The rewrite is mechanical and semantic-free:

```
comptime fn NAME(...)   ->   comptime fn NAME(...)
```

The corpus splits cleanly by domain, which is the argument for doing it in one pass:

- `compiler/std` and the other compiler-provided units become `comptime fn ...;`
  (intrinsics), 25 declarations today.
- User macros and type constructors become `macro`, or stay `comptime fn` where the author
  prefers the canonical form.
- Proof defs become `comptime fn ... -> prop`, or `theorem` where theorem.md is adopted.

Proposed order: spec and grammar first, the parser second (accepting both `comptime fn` and
`comptime fn` for one release and warning on `comptime fn`), the printers third, the corpus last.
The alias window costs one warning and no report or E-code change; the hard cut is also
viable, since nothing has shipped.

## Relation to other proposals

- **`spec/proposals/theorem.md`.** Its canonical target becomes `comptime fn` instead of
  `comptime fn`. The two proposals share the §3.2 rewrite: one sentence defines the mechanism and
  names both surface heads. `theorem` and `macro` are siblings, both surface-only.
- **`spec/proposals/meta-dangerous.md`** (if adopted). It adds `std/meta` entries, i.e.
  more `comptime fn ...;` declarations; no head changes.
- **`spec/proposals/typeof.md`, `simd-vector-types.md`, `enum-underlying-types.md`.** No
  interaction: they add contextual words in type position or new type forms.

## Decisions needed

1. **`macro ... -> prop`.** Error (recommended) — a proof def is not an expansion, and
   `theorem` names it — or allowed as shorthand for a bare proof def? The second choice
   contradicts C.1, which requires a matching law, and would let `macro` cover the fifth
   result kind.
2. **`comptime` contextual (recommended) or reserved?** Contextual follows `theorem`,
   `typeof`, `vec` and `mask`; reserved is simpler for the lexer and costs no identifier
   today (measured: `comptime` is used as an identifier nowhere in the repo).
3. **Alias window for `fn @`.** One release with a deprecation warning (recommended), or a
   hard cut now?
4. **`unsafe comptime fn`.** Keep it unavailable (recommended, as on `comptime fn`), or allow an
   `unsafe` block inside a compile-time body?

## Risks

- **Three words for one mechanism.** Mitigated by stating the rule once in §3.1 ("use
  `macro` for expansions, `theorem` for propositions, `comptime fn` when the result type
  varies or when writing a compiler unit") and by E112 naming the right head.
- **`comptime` is long, and its only follower is `fn`.** The same trade as `diverges`, which
  is recognised only in a result position; the word is the spec's own prose term.
- **`macro` collides with the C-preprocessor vocabulary.** `spec/language.md` uses "macro"
  31 times and `spec/*.md` 63 times, almost all for C macros (§3.3, Q67, Q119). Adoption
  requires writing "C macro" wherever that sense is meant; the sweep is part of the change.
- **Users may reach for the wrong head.** `macro ... -> prop` and `theorem ... -> i32` are
  both E112, each naming the right form.

## Open questions

1. Should the item-level `decl` expansion also get a head (`macro make()` is already one),
   or stay canonical-only?
2. Should `spec/grammar.md` keep `law` as the obligation keyword, or follow theorem.md and
   make `theorem` canonical there too? This proposal assumes `law` stays canonical in
   `spec/rules.md` and `theorem` is its surface head.

## References

- `research-docs/metaprogramming-survey.md` §9 — the two-axis survey, the measured counts,
  the Zig findings and the interaction with `theorem`.
- `spec/proposals/theorem.md` — the sibling proposal and its four desugar forms.
- `spec/language.md` §1.4 (contextual words), §1.5 (`@` and `$`), §3.1 (compile-time
  functions and intrinsics), §3.2 (the definition), §3.5 (splices and result kinds), §9.8,
  §9.9, §15.
- `spec/grammar.md` §2.3 (`fn_decl`, `macro_decl`), §2.4 (`law_decl`, `theorem_decl`).
- `spec/rules.md` B.2, C.1, D.1.
- Zig language reference — `comptime` applies to parameters, expressions, variables and
  blocks, never to a function declaration.
- C `#define` (value and function-like macros); C++ `constexpr`/`consteval`; Rust
  `const fn` and `macro_rules!`; Lean 4 `theorem`.
- Book: ch09 "Compile-Time Execution and Metaprogramming"; ch10 "Laws, Contracts, and Proofs"; ch10.1 "A Programmer's Guide to Verified Software".
