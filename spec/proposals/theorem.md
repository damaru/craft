# Proposal: `theorem` — one keyword for propositions and their proofs

Status: **Adopted** (2026-12-09; ISS-219, adopted with ISS-217)
Affects: `spec/grammar.md` §1.4 (contextual words), §2.4 (`req_member`, `sat_member`, `law_decl`); `spec/rules.md` B.2, B.3, B.5, B.9, C.1, D.1; `spec/language.md` §1.4 (contextual words), §3.1 (a proof def shares its law's name), §9.9 (form list); `spec/generics.md` §4 (the `Ord`/`PartialOrd` declarations); `spec/proofs.md` (redirect); the prototype parser (`experiments/prototype/src/parser.c` `law_decl`, `ast.c` `I_LAW`).
Source: Lean 4 (`theorem` is the only core keyword; `lemma` is a mathlib macro synonym), the mathlib declaration style guide, `research-docs/rules-vs-lean.md` §3 and §5, Bend (`comptime fn` proof defs, open laws).

## Problem

The most common SafeC proof is written as two declarations that repeat the same signature verbatim:

```
law count_down_zero(n: u32) -> eq(u32, count_down(n), 0) by proof;

comptime fn count_down_zero(n: u32) -> eq(u32, count_down(n), 0) {
    match n {
        0       => { return refl(); }
        default => { return count_down_zero(n - 1); }
    }
}
```

The proposition `eq(u32, count_down(n), 0)` appears twice; drift between the two is caught only by the compiler (a signature-mismatch error). For every law that is proved by a recursive proof def, this duplication is the dominant cost of the proof surface, and it is the first thing a newcomer stumbles on (book ch10.1, Step 2).

Lean shows the alternative: one declaration, `theorem count_down_zero (n : Nat) : count_down n = 0 := by ...`. But the SafeC split is not arbitrary, and the proposal keeps it:

- the **law is the obligation** — the unit of reporting (C.6), of the gate (G.4.5), of the assumption set, and of citation at a concrete type (Q178);
- the **evidence is optional and shareable** — `by proof(other)` lets one def serve many laws (satisfactions, contracts);
- **three of the five discharge modes have no body at all** (`by test`, `by assume`, `by check`);
- the `law` **line is reused** inside `requirement` blocks with no `by` clause (B.3) and inside `satisfy` blocks as a name-plus-mode discharge line (B.5).

So the proposal adds `theorem` as *surface syntax* over the unchanged canonical form — exactly the way mathlib adds `lemma` on top of `theorem`.

## Design

### The keyword

`theorem` joins the contextual words (`spec/grammar.md` §1.4 list; `spec/language.md` §1.4). It is recognised at the start of an item and inside `requirement` and `satisfy` blocks — the same positions `law` occupies today. It is not reserved, so no existing identifier breaks. `law` remains accepted as a deprecated alias during migration (Decision 3).

### The four forms

| Position | Form | Meaning | Desugars to |
|---|---|---|---|
| top level, with body | `[vis] theorem f(x: T) -> P { body }` | claim + proof | `[vis] law f(x: T) -> P by proof;` + `comptime fn f(x: T) -> P { body }` (`vis` applies to the law; the proof def is unit-local) |
| top level, no body | `[vis] theorem f(x: T) -> P [by mode];` | claim only (or open if mode omitted) | today's `law` line, verbatim (or open `by proof` with no def) |
| inside `requirement` | `theorem f(x: T) -> P;` | interface proposition; no mode — each satisfaction supplies one (B.3) | today's requirement `law` line (no `by`) |
| inside `satisfy` | `theorem f by mode;` | discharge of an inherited proposition | today's `satisfy` `law name by mode;` line |

Grammar (`spec/grammar.md` §2.4):

```
req_member   = "fn" ident fn_sig ";"
             | "theorem" ident "(" [ param_list ] ")" "->" prop_expr ";" ;

sat_member   = "const" ident "=" expr ";"
             | "theorem" ident "by" discharge ";"
             | ( "requires" | "ensures" ) "by" discharge ";" ;

theorem_decl = vis "theorem" ident "(" [ param_list ] ")" "->" prop_expr
               [ "by" discharge ] ( ";" | block ) ;
```

Rules:

1. **Body present implies proof mode.** With a block, the mode is `by proof` (or omitted); `by proof(other)`, `by test`, `by assume` or `by check` together with a block is an error — the body *is* the proof def, so the modes contradict (new E5xx: "theorem with a body must be discharged `by proof`").
2. **Body absent implies a mode, with one exception** (Decision 1): `theorem f(x: T) -> P;` with neither body nor mode is an **open** theorem — `by proof` with no def — which fails the gate until the body is added (B.2: "An open law fails the gate, as in Bend"). This is the Lean-`sorry`-style TODO marker, and the report says `open` (C.6).
3. **Hypothesis parameters are unchanged** (B.2): `theorem f(x: T, h: P) -> Q`; several hypotheses desugar right-associatively; a hypothesis type may mention only preceding value parameters; hypotheses are erased and forbidden in runtime code, structs and `const`.
4. **The body is an `comptime fn` proof def**, checked exactly as today: only the C.2 proof terms and `return`; C.4 termination; C.5 scope (no floats, `own`, `gc`, `ptr`, drops, interior mutability); no loops, `var`, assignment or `defer` (C.1).
5. **Unit placement is unchanged** (Q98): a theorem and its body are items of one unit; every function the proposition unfolds is declared in that unit or is a `pub` imported function whose body the interface exports.

### Discharge modes — all of them

| Mode | Meaning | Status (C.6) | Example |
|---|---|---|---|
| `by proof`, or a body | a proof def `comptime fn name` with the same name and signature exists in the same unit and checks | `proved`, or `proved assuming: ...` | `count_down_zero` below |
| `by proof(other)` | the proof is the def `other` — one def serves many laws (satisfactions, contracts) | as `by proof` | `theorem irreflexive by proof(refl_at);` |
| `by test(D)` | evaluated over domain `D`: `all()`, `lo..hi`, `sample(n)` (Q92 generator) | `tested over D` | `theorem sort_sorted(xs: [N]i32) -> holds(is_sorted(sort(xs)[0..N])) by test(sample(10000));` |
| `by assume("reason")` | not checked; the reason is required and cites the spec section | `assumed: reason` | `theorem add_zero_u32(x: u32) -> eq(u32, x + 0, x) by assume("§4.1: wrap-around addition of 0");` |
| `by check(name)` | the user checker `name` decides (B.6); if it returns a proof token that checks, the status upgrades to `by proof` | `checked by name` | `theorem u32_add_zero(x: u32) -> eq(u32, x + 0, x) by check(omega);` |
| requirement member | no `by` clause; each satisfaction gives the mode for its own types (B.3) | — | the `Ord` example below |
| open | `by proof` with no def, or a `todo()` in the body | `open` — fails the gate at every level | `theorem collatz(n: u32) -> holds(reaches_one(n));` |

The gate is `--require=LEVEL` with `proved` > `tested` (and `runtime`, ranked with it) > `assumed`; the default is `tested` (G.4.5). `open` and `failed` fail everywhere.

### Propositions and proofs in one page

A proposition is a compile-time value of type `prop` (B.1), built from:

| Constructor | Meaning |
|---|---|
| `eq(T, a, b)` | `a` and `b`, both of type `T`, are equal (definitional, C.3) |
| `holds(P)` | the run-time predicate `P` holds for its arguments |
| `(P, Q) -> R` | implication (curried right-associatively for propositions) |
| `forall(x: T, P(x))` | dependent function type; introduction and elimination are core rules (Q151) |
| `exists(x: T, P(x))` | dependent pair; `exists_intro`/`exists_elim` are prelude entries, so a law using them is `proved assuming` (G.4.7) |

A proof is a term of that proposition (Bend's model, C.1) built only from the C.2 terms:

```
// refl(): both sides have the same normal form (C.3)
theorem add_zero_closed() -> eq(u8, 255 + 1, 0) { return refl(); }   // 255 + 1 wraps to 0 at 8 bits (B.9)

// rewrite(h, p): replace nf(a) by nf(b) using h: eq(T, a, b), then check p
theorem eq_sym(a: u32, b: u32, h: eq(u32, a, b)) -> eq(u32, b, a) {
    return rewrite(h, refl());     // goal becomes eq(u32, b, b); refl() checks
                                     // (std/induct's `sym` is proved exactly this way, I.1)
}

// absurd(h): a hypothesis that normalises to a false equality proves any goal
theorem sorted_short(xs: []i32, h: holds(xs.len <= 1)) -> holds(is_sorted(xs)) {
    if xs.len <= 1 {
        return refl();      // fact (xs.len <= 1, true): is_sorted(xs) is true
    } else {
        return absurd(h);   // h normalises to eq(bool, false, true)
    }
}

// induction: the recursive call name(smaller) is the induction hypothesis (C.4)
theorem count_down_zero(n: u32) -> eq(u32, count_down(n), 0) {
    match n {
        0       => { return refl(); }
        default => { return count_down_zero(n - 1); }
    }
}

// todo(): prints goal, hypotheses and facts; the theorem is open
theorem collatz(n: u32) -> holds(reaches_one(n)) {
    return todo();
}
```

`count_down_zero` in full, showing the desugar:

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

and checks line by line as in the B.2/C.4 worked example: the `0` arm normalises to `eq(u32, 0, 0)` and `refl()` checks; in the `default` arm the fact `(n == 0, false)` unfolds `count_down(n - 1)` to the induction hypothesis, whose argument is smaller by C.4's first pattern, so no termination assumption is recorded.

Requirement and satisfaction — the only positions where a theorem line carries no mode:

```
requirement Ord(T: type) where PartialOrd(T), Eq(T) {
    theorem irreflexive(a: ref(T)) -> holds(!lt(a, a));
    theorem transitive(a: ref(T), b: ref(T), c: ref(T))
        -> (holds(lt(a, b)), holds(lt(b, c))) -> holds(lt(a, c));
}

satisfy Ord(i8) {
    const lt = i8_lt;
    const le = i8_le;
    theorem irreflexive by test(all());
    theorem transitive by test(sample(100000));
}
```

Citation is unchanged (Q178): `Eq.reflexive(i32, &a.x)` names the law `reflexive` of `Eq` at `i32`, and the satisfaction's discharge of that law is recorded in the citing law's assumption set (C.6). Contracts are not theorems: `requires`/`ensures` remain clauses on `fn`, and an `ensures` obligation is cited as `f.ensures` with its own `by mode` (B.4).

### What does not change

- **The canonical form.** Every desugar is exactly today's `law` line (plus the `comptime fn` def). The report (C.6), assumption sets, the gate (G.4.5), the core file (D.3), `judge` and the parse phase (D.1) are untouched — `judge` never sees the word `theorem`.
- **The proof language:** terms (C.2), equality (C.3), static `requires` discharge (C.3a), termination (C.4), scope (C.5), statuses (C.6).
- **Erasure:** propositions and proofs are erased before lowering; no run-time data holds a proof value (G.0 item 3).
- **The prelude** (B.9): `prelude/laws.sc` keeps its file name; its law lines become theorem lines, and the trusted-base rule is unchanged.
- **Diagnostics:** one new E5xx code (body with a non-proof mode); everything else renumbers at most.

### What changes in the spec

| File | Edit |
|---|---|
| `spec/grammar.md` §1.4 | contextual-words list: `law` -> `theorem` (keep `law` during the alias window) |
| `spec/grammar.md` §2.4 | `req_member`, `sat_member`: `law` -> `theorem`; `law_decl` -> `theorem_decl` with the optional block; the two new rules (body implies proof; open default) |
| `spec/rules.md` B.2, B.3, B.5, B.9, C.1, D.1 | rename the item form in the rules and examples; add the new E5xx |
| `spec/language.md` §1.4, §3.1, §9.9 | contextual-word list; "a law and its proof def are one entity"; the form list |
| `spec/generics.md` §4 | the `Ord`/`PartialOrd` declarations use the new keyword |
| `spec/proofs.md` | redirect text |
| `experiments/prototype/src/parser.c`, `ast.c` | `law_decl` and the `I_LAW` token: accept `theorem`, keep `law` as an alias |
| book ch10, ch10.1 | examples; the mental model ("a proof is a function that never runs") is unchanged |

### Migration

The compiler is pre-M7 (the proof core is unbuilt; only the `by check` entry point exists) and the prototype parser already accepts `law` (`parser.c` `law_decl`). The cheapest path: rename cleanly in the spec now, since nothing has shipped; the prototype accepts both spellings for one release and reports `law` as a deprecated alias (or drops it immediately). The alias needs no report-format or E-code change.

## Relation to Lean and mathlib

- **Lean 4**: `theorem` is the only core keyword for named propositions. `lemma` is not core — mathlib provides it as a macro synonym (`Mathlib.Tactic.Lemma`; "the `lemma` keyword is gone from Lean 4 core", G. Ebner). `corollary` is not a keyword at all (proposed on Zulip in 2021, never adopted); Lean 3's parser had a wider synonym family (`proposition`, `claim`, `fact`). `example` is an anonymous theorem. All of them elaborate to the same declaration form — the kernel never distinguishes them, and the word only signals the expository role (main result vs. helper vs. easy consequence).
- **SafeC takes one keyword.** Since Lean's aliases carry no meaning, `theorem` suffices; `lemma`/`corollary` can be added later as pure desugar macros — mathlib's exact approach — at zero semantic and zero trust cost.
- **Where SafeC's `theorem` differs from Lean's:**

| | Lean 4 | SafeC |
|---|---|---|
| discharge | `:= by ...` (tactics) or `:= sorry` | a term body, or an explicit `by mode`; `sorry` corresponds to `todo()`/an open theorem, and the report says `open` |
| shared evidence | `theorem f := g`-style references | `by proof(other)` |
| hypotheses | binders `(h : P)` | typed hypothesis parameters, erased (B.2) |
| quantifiers | `∀ x, P x` | `forall(x: T, P(x))`, `exists(x: T, P(x))` (Q151, G.4.7) |
| status | kernel-checked, or `sorry` | graded: `proved` / `proved assuming` / `tested over D` / `checked by name` / `assumed` / `open` / `failed`, with an assumption set and a build gate (C.6, G.4.5) |
| second opinion | `#print axioms`, the kernel | `judge` re-checks the core file independently (D.3) |
| tactics | `simp`, `omega`, `grind` | none by design (`rules-vs-lean.md` §5); an omega-like decision procedure arrives as a `by check(omega)` user checker (G.2) |

## Decisions needed

1. **Open default.** Should `theorem f(x: T) -> P;` (no body, no mode) be an open theorem — recommended: yes, a gate-failing TODO marker matching Bend's open law and Lean's `sorry` workflow — or an error requiring an explicit mode?
2. **Report vocabulary.** Keep "law" as the concept noun in report prose ("each law's report line", "open law"), or follow the keyword ("theorem")? Recommendation: follow the keyword in new prose; keep the `prelude/laws.sc` file name (it is referenced across the spec, and "laws" still reads as "the prelude's obligations").
3. **Migration.** Clean rename now — recommended, nothing has shipped and the compiler is pre-M7 — or keep `law` as a deprecated alias for one release? The prototype accepts both spellings meanwhile.

## References

- Lean 4 reference — declarations (`theorem`, `example`); mathlib `Mathlib.Tactic.Lemma` (the `lemma` synonym); the leanprover-community style guide (lemma/theorem/corollary conventions); Zulip 2021 "lemma" thread (`corollary` never adopted); Stack Overflow, "Lean4 problem when replacing theorem with lemma".
- `research-docs/rules-vs-lean.md` §3 (where they differ: tactics, automation, assumption sets, `judge`), §5 (ideas not adopted: tactics, SMT).
- Bend — `comptime fn` proof defs; open laws fail the gate (B.2, "as in Bend"); Bend's two-file split is rejected in SafeC (C.1).
- `spec/rules.md` — B.1 (proposition constructors), B.2 (law form, modes, the Q92 sample generator, hypothesis parameters), B.3 (requirements, satisfactions, Q178 citations), B.4 (contracts), B.5, B.6 (user checkers), B.9 (the prelude), C.1–C.6 (proof language, statuses), C.3a (static `requires`), D.1/D.3 (phases, `judge`), G.2 (decision procedures outside the core), G.4.5 (the gate), G.4.7 (`exists`), Q87 (normative status), Q92, Q98 (unit placement), Q151 (quantifiers), Q178.
- `spec/grammar.md` §1.4 (contextual words), §2.4 (the forms), §2.9 (quantifier primaries).
- `spec/language.md` §1.4, §3.1 (a proof def shares its law's name), §9.9 (the form list), Annex A.
- Book: ch10 "Laws, Contracts, and Proofs"; ch10.1 "A Programmer's Guide to Verified Software" (the Steps 1–6 path this syntax serves).