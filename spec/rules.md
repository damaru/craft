# Rules, laws, and proofs in SafeC: draft specification and verifier design

Date: 2026-12-02; synchronized with `spec/language.md` on 2026-12-03 (log items 78 to 87); updated with the 8 `fix-rules-*` decisions on 2026-12-04 (log items 88 to 95). Status: **draft, refined twice** (see "Refinement log" at the end). Part A says which parts are decided, which are proposals, and which are open. Nothing in parts B to E is normative until it is recorded in `spec/language.md` Annex A; Annex A now records the decided parts (Q-P1 to Q-P3, G.4, G.5, H, I), and `spec/language.md` §9.9 lists the forms. This document replaces the survey that was here; the survey's comparison table and sources are kept in Annex S.

Related: `spec/language.md` (§3, §4.2, §4.3b, §4.8, §6.7, §7.1, §8.4, §9.7, §9.8, §9.9, §10, §15.3, Annex A), `spec/proofs.md` (placeholder this document is meant to fill), `requirements.md` (REQ-21, REQ-22, FR-20.5, FR-22.1 to FR-22.7), `research-docs/candidates.md` (F2, F4, F9), `research-docs/bend2.md` (Laws and Proofs; Recursion and Termination; the `--verdict` paragraph and "Under the Hood").

---

## A. Status and scope

**Decided** (by the user or by the spec; not reopened here):
- D1. Rules, laws and proofs are written in SafeC. There is no separate proof language and no external prover (Z3, Viper, CBMC, Lean). Proofs go through SafeC's parser, type checker and interpreter (user, 2026-12-02).
- D2. A compile-time function is defined `fn @name(...)` and called `name(...)` (§3.1, §3.5, Q20).
- D3. A constraint is not limited to types; it may state a semantic property such as ordering, purity or idempotence (§9.8, FR-22.3).
- D4. A semantic constraint is proved by the checker or assumed by the programmer, and the source says which (§9.8, FR-22.7, design rule 2).
- D5. User-defined checkers, linters, rules and proof or constraint verifiers are compile-time functions; they may read the program but may not change its types, ownership, access or lifetimes (FR-20.5).
- D6. The trusted core is small and auditable, and claimed proofs get a second, independent check, in the spirit of Bend's `--verdict` (user).
- D7. Compile-time code runs under a fuel budget (§3.2). Floating-point values are outside the compile-time subset (Q46).

**Proposed** (this document): the item forms `requirement`, `satisfy`, `law`, the contract clauses `requires` and `ensures`, the discharge clause `by`, the proposition constructors `eq` and `holds`, the prelude rule (B.9), the proof terms `refl`, `rewrite`, `absurd` and `todo`, the status words (C.6), the checker phases, the report format, and the verifier components and build order. Items marked **recommended** are proposals with a stated alternative.

**Decided** (G.0, G.2, G.3; recorded in `spec/language.md` Annex A): Q-P1 is option B (propositions may mention values in types), Q-P2 is definitional equality (A), Q-P3 is C (induction principles as library functions, each proved by recursive proof defs), and hypothesis parameters (B.2, language §9.9). Part G keeps each decision with its reasons and the rejected alternatives. Further open items are listed in G.4.

**Scope of the minimum.** This draft specifies only what indexing (`directory["John"]`), generic bounds (`where T: Ord`) and laws such as "sort returns a sorted array" need. User checkers are given an entry point (B.6) and a trust rule, and nothing more.

---

## B. Language of rules

Five forms. All are SafeC items or clauses. None of them is lowered to C, except the run-time check of a `requires` clause (B.4).

| Form | States | Written |
|---|---|---|
| requirement | a named set of operations and laws over type parameters | `requirement Name(T: type, ...) { ... }` |
| law | a proposition over its parameters, with a discharge mode | `law name(params) -> P by mode;` |
| contract | a precondition and postcondition on one function | `fn f(...) -> R requires(e) ensures((r) => e) by mode { ... }` |
| satisfaction | which types meet a requirement, and with which functions | `satisfy Name(Args) { ... }` |
| proof | a value of the proposition's type | `fn @name(params) -> P { ... }` |

### B.1 Propositions

A proposition is a compile-time value of the compiler-defined type `prop`. Like `type` and `token` (§3.5), `prop` exists only at compile time. A proposition is built by compile-time functions from the prelude:

| Constructor | Meaning |
|---|---|
| `eq(T, a, b)` | `a` and `b`, both of type `T`, are equal (meaning: Q-P2) |
| `holds(e)` | `eq(bool, e, true)` |
| `(P, Q) -> R` | if `P` and `Q` hold then `R` holds; this is the function type of §4.6 with propositions as its types |

- The expression arguments of `eq` and `holds` are `token` parameters: they receive the argument's syntax, unevaluated, under Q48. (Q48: `expr` parameters are unevaluated too, so either declaration works; F.2 #16 is settled.) The elaborator then requires each token to be an expression. Inside them, the law's parameters are free variables.
- **Recommended:** an argument that already has type `token` (a `quote`, or a `token` parameter) is passed as its value, not as the syntax of the `quote` form. This lets a user define a proposition constructor as a compile-time function returning `prop`, for example `fn @sorted(xs: token) -> prop { return holds(quote { is_sorted($xs) }); }`. This is the user-defined constraint kind of FR-22.4.
- The functions and types a proposition may mention are limited by Q-P1 (G.1): pure functions over value types, with no floats.

### B.2 Law

```
law name(x: T, y: U) -> P by mode;
```

- The parameters are universally quantified. `P` is a proposition over them.
- `by mode` is required. A law without it is an error: the source always states how the claim is discharged (D4).

| Mode | Meaning | Reported as |
|---|---|---|
| `by proof` | a proof def `fn @name` with the same name and the same signature exists in the same translation unit and checks (part C) | `proved`, or `proved assuming: ...` (C.6) |
| `by proof(other)` | the proof is the def `other` (used in satisfactions and contracts, where one name serves many laws) | as `by proof` |
| `by test(D)` | evaluated over domain `D`; any failure is a counterexample | `tested over D` |
| `by assume("reason")` | not checked; the reason is required | `assumed: reason` |
| `by check(name)` | the user checker `name` decides it (B.6) | `checked by name`, or as `by proof` if it returns a proof that checks |

Domains for `by test`: `all()` (every value of the parameter types; an error when there are more than 2^20, the prototype's `LAW_EXACT_MAX`), `lo..hi` (one integer parameter), `sample(n)` (n inputs from the fixed-seed generator of `experiments/prototype/src/laws.c`, so every run tests the same inputs). FR-22.7 has two modes: a tested law is an assumed law that carries recorded evidence (conflict F.2 #10).

A law with `by proof` and no def is **open**. An open law fails the gate, as in Bend.

**Translation-unit placement (decided 2026-12-04).** A `law` and its proof def are items of one translation unit, which must contain the declaration (and body) of every function the law's proposition unfolds (files brought in by `include` are part of that unit; separately compiled units are not). A law that unfolds a function from another translation unit is an error naming both units. `prelude/laws.sc` (B.9) is the sole exception, checked when the prelude unit is built. (Satisfactions already follow a same-unit rule in H.3.)

**Hypothesis parameters** (decided 2026-12-04; language §9.9; chosen over passing the hypothesis as a `bool`, see Refinement log item 8). A law and its proof def may list, after their value parameters, parameters whose type is a proposition: `law name(x: T, h: P) -> Q`. Multiple hypothesis parameters desugar right-associatively: `law name(x: T, h1: P1, h2: P2) -> Q` states the same proposition as `law name(x: T) -> (P1) -> ((P2) -> Q)`, and the proof def may use either signature. Rules:
- A hypothesis type may mention only the value parameters listed before it (not earlier hypothesis parameters).
- A hypothesis parameter exists only in laws, proof defs and function literals inside proof defs. It is not allowed in runtime functions, ordinary `fn @` functions, struct fields or `const` values outside proofs. This keeps the ban on run-time proof values (G.0, item 3): propositions may appear in types, but no run-time data holds a proof value.
- At a call `name(args, p)` (sugar for `name(args)(p)`, C.2), the value arguments are substituted into `P`, the result is normalised under the facts in scope at the call (C.3), and `p` must check against it. The argument is a proof term: it is checked, never evaluated, and erased.
- Inside the body, `h` can be used only by the proof terms of C.2 (`absurd`, `rewrite`, application, or as an argument). It cannot be the scrutinee of a `match` or the condition of an `if`.

### B.3 Requirement (signature list plus laws)

```
requirement Ord(T: type) {
    fn lt(a: T, b: T) -> bool;
    law irreflexive(a: T) -> holds(!lt(a, a));
    law transitive(a: T, b: T, c: T) -> (holds(lt(a, b)), holds(lt(b, c))) -> holds(lt(a, c));
}
```

- A requirement is a compile-time entity (FR-22.4). Its parameters are compile-time parameters (`T: type`, §9.8).
- `fn` lines are signatures with no body. A receiver is written with its mode as a type, `self: ref(T)` or `self: mut(T)` (§9.2). `self: &T` and `self: ^T` are the same types by the borrow type sugar of §4.2 (F.2 #5).
- `law` lines have no `by` clause. Each satisfaction gives the mode for its own types.
- A signature may carry contract clauses (B.4). They bind every satisfying function.
- `where T: Ord` (§9.8) is sugar for `where Ord(T)`. A requirement with several parameters is written in full: `where Index(T, K, V)`.
- Inside a template constrained by `Ord(T)`, the body may call `lt(a, b)` on values of `T` and nothing else (FR-22.2).

### B.4 Contract on a function

```
fn f(params) -> R
    requires(e1)
    ensures((r) => e2)
    by mode
{ ... }
```

- `requires(e)` is a `bool` expression over the parameters. `ensures(lit)` takes a function literal (§4.6) whose parameter is the result; no reserved name such as `result` is introduced.
- `by mode` applies to the `ensures` clauses and is required when there is at least one. The contract is the law `(holds(e1)) -> holds(e2[r := f(params)])`, discharged by that mode.
- A `requires` clause makes an obligation at every call, checked by the ordinary-code judgment `G |- e ==> b` of C.3a (not the full proof normaliser). If `G |- req ==> false` (including closed `false`), the call is rejected at compile time. If `G |- req ==> true`, the call is discharged statically (`proved`) and no run-time check is emitted. Otherwise it is checked at run time, trapping when false (the rule §7.1 uses for division by zero); the report records it as `checked at run time` with gate level `runtime` (G.4.5, G.4.6).
- A postcondition about the new state of a `mut` parameter is written with `old(x)` in `ensures` (G.4.6, language §9.9). `old(x)` appears only in `ensures`, for a `mut` parameter of copyable type.

### B.5 Satisfaction

```
satisfy Ord(i8) {
    const lt = i8_lt;
    law irreflexive by test(all());
    law transitive by test(sample(100000));
}
```

- Each `fn` of the requirement is bound by a `const` line to an existing function, method or anonymous function (§6.3). Its type must equal the requirement's signature with the arguments substituted. The receiver mode is part of the signature (§6.7).
- Each `law` of the requirement needs a `law name by mode;` line. A missing line is an error, so a type never meets a law silently. The structural alternative, where a type meets a requirement just by having the right operations, is rejected for the same reason (old survey §6).
- Contract rule (behavioural subtyping, taken from Prusti and Verus, Annex S): the requirement's `requires` must imply the bound function's `requires`, and the bound function's `ensures` must imply the requirement's. When the two clauses are identical after substitution, the obligation is discharged at once. Otherwise the satisfaction states a mode for it: `requires by mode;` or `ensures by mode;`. Any bound clause beyond these is an error (G.4.1).
- A satisfaction is checked where it is written, not where it is used. Coherence (at most one satisfaction for each requirement and argument list) is settled by H.2 and H.3.
- The prelude gives the satisfactions of the primitive types (`Ord(i32)` and so on). Their law lines are prelude entries under B.9.

### B.6 User checkers (entry point only)

`by check(name)` runs the compile-time function `fn @name(item: decl) -> verdict` on the law. `decl` is the token category of §3.5. The checker returns one of three things:
1. a proof token: the core checks it (part C), and the law gets the status of a `by proof` law (C.6). A checker that returns proofs (a decision procedure, say) is untrusted, because its output is checked;
2. a pass or a fail with diagnostics: the law is `checked by name`, and that checker is listed as trusted for it;
3. an error: the law fails.

Linters over whole declarations use the same function shape, under the built-in domain `lint`. Checkers register by name, and the types `verdict` and `diag` are built in (G.4.4). FR-20.5 limits a checker to reading the program.

### B.7 Worked example: indexing `directory["John"]`

```
requirement Index(T: type, K: type, V: type) {
    fn has(self: ref(T), key: K) -> bool;
    fn get(self: ref(T), key: K) -> V
        requires(has(self, key));
}

struct Directory { ... }
fn dir_has(d: ref(Directory), name: str) -> bool { ... }
fn dir_get(d: ref(Directory), name: str) -> u32
    requires(dir_has(d, name))
{ ... }

satisfy Index(Directory, str, u32) {
    const has = dir_has;
    const get = dir_get;
}

fn john(directory: ref(Directory)) -> u32 {
    return directory["John"];
}
```

- `x[k]` on a type with a satisfaction of `Index` means `get(&x, k)` with the bound `get` when `x` is a `T`, and `get(x, k)` when `x` is already a `ref(T)`; `get` returns `V` by value. §7.1 now states indexing in these terms. The prelude gives arrays, slices and hashtables compiler-provided satisfactions, and only the prelude does (G.4.0), so §4.3 and §7.1 keep their meaning. (The earlier draft wrote `const n = directory["John"];` at top level, which §6.4 forbids: a top-level `const` is a compile-time constant.)
- After substitution, the `requires` of `dir_get` is the same as the requirement's, so the contract rule (B.5) is discharged at once.
- `directory["John"]` makes the obligation `holds(dir_has(directory, "John"))`. It becomes a run-time check that traps (B.4), which is the behaviour §7.1 states for an absent hashtable key.
- Syntax and place context select the requirement (language §7.1): `x[k]` in value position uses `Index` (here `directory["John"]` copies `u32`); `&x[k]`, `x[k].field`, and `x[k].method()` use `IndexRef`; `^x[k]`, `x[k].field = v`, and `x[k].mut_method()` use `IndexMut`; `x[k] = e` uses `IndexSet`. A type may satisfy at most one of each requirement for a given `(T, K)`.

### B.8 Worked example: sort returns a sorted array

```
fn is_sorted(xs: []i32) -> bool {
    if xs.len <= 1 { return true; }
    if xs[0] > xs[1] { return false; }
    return is_sorted(xs[1..]);
}

const N: u64 = 8;

fn sort(xs: [N]i32) -> [N]i32
    ensures((r) => is_sorted(r[0..N]))
    by test(sample(10000))
{ ... }
```

The same claim written as a law instead of a contract:

```
law sort_sorted(xs: [N]i32) -> holds(is_sorted(sort(xs)[0..N])) by test(sample(10000));
```

Report (text form):

```
sort.ensures       tested over sample(10000) of [8]i32   sort.sc:9
sort_sorted        tested over sample(10000) of [8]i32   sort.sc:10
```

- `is_sorted` is written recursively so that a proof can use induction (Q-P3).
- A permutation clause (`is_perm(xs[0..N], r[0..N])`) belongs in the same `ensures`, and is left out here to keep the example short.
- `is_sorted` passes the termination check of C.4 because the path to `is_sorted(xs[1..])` carries the fact (`xs.len <= 1`, false) from the fall-through rule of C.3, so `xs.len >= 2`.
- To move from `tested` to `proved`, change the mode to `by proof` and write `fn @sort_sorted`. If that proof uses a lemma `insert_sorted` that is still `by assume("pending")`, the report says `sort_sorted  proved assuming: insert_sorted (assumed: pending)`, never `proved` (C.6).

### B.9 The prelude: the trusted list of assumptions

**Recommended** (answers the known weakness that prelude laws are trusted but unlisted):
- The prelude's laws and the law lines of its satisfactions are one fixed list in one file, `prelude/laws.sc`. No other file of the prelude, and no compiler table, may state a law. A user program cannot add to the list; it states its own assumptions with `by assume` in its own files.
- Each entry carries its reason: `law add_zero_u32(x: u32) -> eq(u32, x + 0, x) by assume("§4.1: wrap-around addition of 0");`. A reason cites the spec section that makes the law true.
- An entry whose domain is at most 2^20 values (one 8-bit or 16-bit parameter, or two 8-bit ones) uses `by test(all())` instead of `by assume`. A law still has one mode: the 8-bit and 16-bit versions are separate entries from the 32-bit and 64-bit ones.
- The tool reports the total (`prelude: 41 entries, 29 assumed, 12 tested over all()`), the SHA-256 of the file, and, for each law, the entries it uses (C.6). The core file (D.3) records the same hash, so `judge` checks against the same list.
- Adding, removing or changing an entry is a change to the trusted base. It needs review, and the change log of `prelude/laws.sc` records who reviewed it.

**What the core proves without the prelude.** An integer identity needs no entry when both sides reduce to the same term under the normaliser of C.3, which applies the wrap-around semantics of §4.1 and §7.1. That happens in two cases:
1. both sides are closed: `eq(u8, 255 + 1, 0)` and `eq(i8, -128 - 1, 127)` are proved by `refl()`;
2. both sides reduce to the same neutral term after unfolding and substitution: `eq(u32, add(x, y), x + y)`, where `fn add(a: u32, b: u32) -> u32 { return a + b; }`, is proved by `refl()`.

An identity that needs an algebraic step on a neutral term, such as `x + 0 == x` or `x + y == y + x`, is not proved by the core. It is a prelude entry, or a user lemma that cites one. A case split does not help, even at 8 bits: in an exhaustive `match` with no `default`, an arm is taken only when a fact selects it, and in a `default` arm `x` stays neutral (C.3).

---

## C. Proof language

### C.1 What a proof is

A proof of `P` is a SafeC value of type `P` (Bend's model: a proposition is a type, and a proof is a def of that type, with no tactics). A proof of the law `name` is a compile-time function with the same name and the same signature:

```
law name(x: T) -> P by proof;
fn @name(x: T) -> P { ... }
```

- Bend keeps claims and proofs in two files (`LAWS.bend` written by a human, `PROOF.bend` written by a tool). SafeC keeps the same split by convention: `laws.sc` holds `law` items, and `proof.sc` includes it (§3.3) and holds the `fn @` proofs. A proof file that does not include its laws file is an error.
- A proof def is checked, never run, and never lowered (§3.1 says a `fn @` is run by the interpreter; F.2 #17). Its name follows §3.1: a law and a runtime function cannot share a name. A law and its proof def are one entity, so they may share theirs.
- A proof def's body uses only the forms of C.2 and `return`. Loops, `var`, assignment and `defer` are errors in a proof def.

### C.2 Proof terms

These are the only terms with proof meaning. Everything else is ordinary SafeC, checked by the ordinary type checker.

| Term | Checks against | Rule |
|---|---|---|
| `refl()` | `eq(T, a, b)` | `a` and `b` have the same normal form (C.3) |
| `rewrite(h, p)` | goal `G` | `h: eq(T, a, b)`; normalise `G` and `a`, replace every occurrence of `nf(a)` in `nf(G)` with `nf(b)` (capture-avoiding, descending under binders and into type arguments; no-op if absent), check `G'` is well-typed, and check `p` against `G'`; elaborates to a motive-annotated `rewrite(motive, h, p)` in the core file (D.3) |
| `absurd(h)` | any goal | `h: eq(T, a, b)` where `a` and `b` normalise to different literals or enum variants |
| `(h1, h2) => q` | `(P1, P2) -> Q` | `q` checks against `Q`, with `h1: P1` and `h2: P2` in scope |
| `p(h)` | `Q` | unary proof application: `p: (P) -> Q` and `h: P`. Scoped strictly to proposition implication (runtime function types in §4.6 are uncurried). `p(h1, ..., hn)` is sugar for `p(h1)...(hn)`, matching `(P1, P2) -> Q` as `(P1) -> ((P2) -> Q)` (F.2 #6). A partial proof application may be bound with `const` inside a proof def |
| `lemma(args)` | the lemma's proposition, with `args` substituted | the call of another law; the dependency is recorded (C.6) |
| `name(smaller)` inside `fn @name` | the same, with `smaller` substituted | the induction hypothesis (C.4) |
| `const h: P = e;` | (a statement) | `e` checks against `P`; `h` is then in scope |
| `match x { ... }`, `if c { ... } else { ... }` | goal `G` | case refinement (C.3) |
| `todo()` | any goal | prints the goal, the hypotheses and the facts in scope (FR-21.7); the law is **open** |

- Both sides of `h` in `rewrite` and `absurd`, and the goal, are normalised under the same facts before they are compared.
- A proof splits cases with `if`, not `when`. `when` (§3.1) keeps one branch of a condition known at compile time; a proof's condition is usually a neutral term, and both branches must be checked. `when` in a proof def keeps its §3.1 meaning and is an error when its condition is not closed.

`sym`, `trans`, `cong` and `rewrite_at(motive, h, p)` (for rewriting selected occurrences; provable from surface `rewrite` because `motive` is an opaque parameter) are library lemmas proved from these terms (I.1). They are not part of the core.

**Binder form.** `(x, h) => q`, a function literal with a proof binder, is the proof term form used by `exists_elim` (G.4.7). It is a proof term only, not a run-time closure.

### C.3 Equality (Q-P2, decided: definitional)

`refl()` is accepted when both sides reduce to the same normal form. The interpreter computes the normal form:
- A closed term is evaluated as compile-time code is evaluated (§3.2), with the integer semantics of §4.1 and §7.1 (wrap-around at the type's width; traps).
- A free variable is a neutral term. A primitive operation on a neutral term stays as written: `x + 0` is not reduced to `x`.
- A call is unfolded when its body, evaluated with the facts in scope, reaches a `return` without getting stuck at a `match` or `if` on a neutral term; the call is replaced by the returned term. Otherwise the call stays as written, as a neutral term. This keeps `count_down(n - 1)` in the form in which the induction hypothesis states it. A range `for` (section 8.5) is unfolded as recursion over its range (G.4.2).
- A term that traps or runs out of fuel has no normal form. `refl()` then fails with "no normal form"; it never succeeds.
- Normal forms are compared structurally, up to renaming of bound variables: by type, then recursively by normal form of each element/field in declaration or iteration order, never by pointer identity (arrays by elements in order, length is part of the type; structs by fields in declaration order; enums by tag then payload; slices and `str` by length then elements/bytes). Neutral aggregates (e.g. `[3]i32{x, 1, 2}` for free `x`) compare structurally as well. `union` and any aggregate containing a non-C.5 type (`own`, `gc`, `ptr`, `f32`, `f64`, `union`) are excluded from `eq`. Aggregate comparison charges fuel per element/field compared.

**Case refinement.** A *fact* is a pair (`bool` term, value). The facts in scope apply to the goal, to the hypotheses, and to every function body the normaliser unfolds while checking that part of the proof.
- `match x { c1 => B1 ... ck => Bk }`, with an optional `default => D` arm, where `x` is a value parameter (as in Bend, the scrutinee is a variable; payload bindings are those of language §4.3b):
  - in arm `ci`, `x := ci` is substituted in the goal, the hypotheses and the facts, and `Bi` is checked;
  - in the `default` arm, nothing is substituted. The arm adds exactly the facts (`x == c1`, false), ..., (`x == ck`, false), one for each literal or variant listed in *this* `match`, and nothing else. In particular, `default` after listing every variant but one does not fix `x` to the remaining variant.
  - an exhaustive `match` (language §8.4) has no `default`; each listed pattern's arm is checked with its substitution, as above.
- `if c { T } else { E }`: `T` is checked with the fact (`c`, true), and `E` with (`c`, false). `c` may be any `bool` expression.
- Fall-through: after `if c { T }` with no `else`, where every path through `T` ends in `return`, the rest of the block has the fact (`c`, false). (`is_sorted` in B.8 relies on this.)
- The normaliser uses facts in three places. A term whose normal form equals a fact's term, up to renaming, reduces to the fact's value. Given (`x == c`, false), `x != c` reduces to `true`. A `match` on a neutral `x` takes the arm whose pattern is `c` when there is a fact (`x == c`, true); it takes its `default` arm when the `match` has one and there is a fact (`x == c`, false) for every pattern `c` that this `match` lists; otherwise it is stuck. An exhaustive `match` with no `default` is stuck unless a fact selects one of its arms.
- No other reasoning is done with facts. In particular, (`x == 0`, false) does not reduce `x > 0` on a `u32`.

**Integer identities** are covered by B.9: the core proves one only when both sides reduce to the same term under wrap-around. All others are prelude entries. The core has no arithmetic rules (G.2).

### C.3a Static `requires` discharge in ordinary code (decided 2026-12-04)

Proof defs use the full normaliser of C.3. Ordinary (non-proof) functions share the same `(term, bool)` fact model but use a small, fuel-free, two-sided structural judgment `G |- e ==> b` (`b in {true, false}`) to discharge call-site `requires`:
- `(fact)`: if `(e, b)` is in `G`, then `G |- e ==> b`.
- `(not)`, `(and)`, `(or)`, `(eq-bool)`: standard truth-table rules; given `(x == c, false)`, `x != c ==> true`.
- `(closed)`: a closed `e` with no user calls is evaluated once under §4.1/§7.1 semantics; if it traps, the judgment does not hold.
- No unfolding of calls with free variables, no prelude laws (B.9), and no arithmetic identities (G.2). A syntactic call term (e.g. `if is_positive(n) { f(n) }`) is discharged by `(fact)` when `is_positive` is C.5-pure.

**Fact grammar and invalidation (ordinary code):**
- A fact term may contain no dereference, no index, and no `mut`/`^` argument; it may mention only `const` bindings, value parameters, `var` locals, and field reads of `ref` bindings (never `mut` parameters, `own`/`gc`/`ptr` bindings, or `var` globals). Every function call in a fact term must be C.5-pure.
- Any condition containing an impure call or a `mut`/`^` argument forms no fact and invalidates affected variables before entering the branch/loop body.
- Assignment to `v`, or a call with a `mut`/`^` argument containing `v`, drops every fact containing `v`. Entering `unsafe` clears `G` and forms no facts.
- **Loops:** before checking a loop body (and before a C-`for` step), drop from `G` every fact mentioning any variable assigned or passed as `mut`/`^` anywhere in the body or step (loop-entry invalidation). For `while e` and C-`for (init; e; step)`, add `(e, true)` inside the body (if well-formed) and `(e, false)` after the loop unless the body contains a `break` exiting that loop. Range `for`, element `for`, and `decreases(e)` add no fact.
- **`match`:** in ordinary code, do not substitute `x := ci`; add `(x == ci, true)` to `G` so assignment to `x` invalidates it automatically.

### C.4 Induction and termination (Q-P3, decided: recursive proof defs; library induction principles are proved with them)

The recursive call of a proof def is the induction hypothesis. Every recursive call must pass a structural check, because a proof that does not terminate proves anything (Bend's `def loop() -> {0 == 1 : U32}: loop()`):
- the arguments are read from left to right: each is passed unchanged until one is smaller, and the ones after it are free (Bend's rule);
- *smaller* is one of: `n - 1` for an unsigned `n` under the fact (`n == 0`, false); `s[k..]` for a literal `k >= 1` under a fact that gives `s.len >= k`, namely (`s.len == 0`, false) when `k = 1`, or (`s.len <= c`, false) with `c >= k - 1`; and the payload bound from a tagged-union variant (§4.3b), once the size rule for payloads is fixed (Still open);
- hypothesis arguments are not compared; they follow the value arguments;
- a cycle of proof defs through lemma calls, including mutual recursion, is an error.

The same check applies to every function that a proposition calls, with the facts of its own `match` and `if` statements. A range `for` (§8.5) passes. A `while` or C-style `for` loop passes when it carries a `decreases(e)` measure that is a non-negative integer and strictly decreases on every iteration (language §8.5, §9.7); without one it does not pass. A function that fails the check may still appear in a proposition, but the status of every law that unfolds it records `termination of f` as an assumption (C.6; D4, rule 2). §9.7 is unchanged for all other code (conflict F.2 #3).

Example (complete):

```
fn count_down(n: u32) -> u32 {
    match n {
        0 => { return 0; }
        default => { return count_down(n - 1); }
    }
}

law count_down_zero(n: u32) -> eq(u32, count_down(n), 0) by proof;

fn @count_down_zero(n: u32) -> eq(u32, count_down(n), 0) {
    match n {
        0 => { return refl(); }
        default => { return count_down_zero(n - 1); }
    }
}
```

Check, line by line, against C.3 and this section:

| Line | Facts | Goal, normalised | Why the line checks |
|---|---|---|---|
| `count_down` | | | passes C.4: in `default`, (`n == 0`, false) holds and `n` is unsigned, so `n - 1` is smaller; `count_down_zero` therefore records no termination assumption |
| `match n` | none | `eq(u32, count_down(n), 0)` | `count_down(n)` is stuck: its `match n` is on a neutral `n` with no facts |
| `0 => return refl();` | none (`n := 0` substituted) | `eq(u32, count_down(0), 0)` becomes `eq(u32, 0, 0)` | the closed `match 0` takes arm `0`; both sides are `0` |
| `default => return count_down_zero(n - 1);` | (`n == 0`, false) | `eq(u32, count_down(n - 1), 0)` | `count_down`'s `match n` lists only `0`, and the fact covers it, so the default arm is taken and the call unfolds to `count_down(n - 1)`. That call is stuck (no fact on `n - 1`). The induction hypothesis has the type `eq(u32, count_down(n - 1), 0)`, which is the same term; its argument is smaller by the first row |

Example with a hypothesis parameter and `absurd`:

```
law sorted_short(xs: []i32, h: holds(xs.len <= 1)) -> holds(is_sorted(xs)) by proof;

fn @sorted_short(xs: []i32, h: holds(xs.len <= 1)) -> holds(is_sorted(xs)) {
    if xs.len <= 1 {
        return refl();     // fact (xs.len <= 1, true): is_sorted(xs) takes its first return, so true
    } else {
        return absurd(h);  // fact (xs.len <= 1, false): h normalises to eq(bool, false, true)
    }
}
```

Example with `rewrite` (no `refl()` alone works here: `count_down(n)` is stuck, so `count_down(n) + 1` does not reduce to `1`):

```
law count_down_plus_one(n: u32) -> eq(u32, count_down(n) + 1, 1) by proof;

fn @count_down_plus_one(n: u32) -> eq(u32, count_down(n) + 1, 1) {
    return rewrite(count_down_zero(n), refl());
}
```

- `count_down_zero(n)` is a lemma call of type `eq(u32, count_down(n), 0)`. It is not a recursive call, so C.4's size check does not apply to it.
- With no facts, the goal's normal form contains `count_down(n)`, the normal form of the lemma's left side. It is replaced by `0`, giving `eq(u32, 0 + 1, 1)`. The closed sum reduces to `1`, so `refl()` checks.
- The only dependency is `count_down_zero`, which is `proved`, so this law is `proved` too.

### C.5 What a proof may not depend on

A proof, and every function its proposition unfolds, may not use: `unsafe` code, foreign functions (§13.3), `ptr`, `own` or `gc` values, `union` values, allocation, writes through `mut`, `var` globals, or floating-point values (Q46). (Because writes through `mut` are barred, any slice value in a proof is read-only by construction.) A violation is an error at the proof, and it names the offending definition (Bend: a def that relies on `@unsafe` or foreign code is reported by name). An `ensures` that uses `old(x)` on a function that writes through `mut` cannot be proved with `by proof`; it is `test`, `assume` or `check` (G.4.6).

### C.6 Status and dependencies

Each law's report line names three things: its discharge mode (B.2), its status, and its *assumption set*. The assumption set is the transitive closure, through lemma calls and through the laws of the satisfactions a proof uses, of:
- laws that are `tested`, `assumed`, `checked by` a user checker, or `open`;
- `termination of f`, for each function the law unfolds that fails C.4;
- prelude entries (B.9), named one by one, whether `assumed` or `tested over all()`.

Status words (proposed):

| Status | When |
|---|---|
| `proved` | the proof checks and the assumption set is empty |
| `proved assuming: a, b, ...` | the proof checks and the assumption set is not empty; every element is listed with its own status |
| `tested over D`, `assumed: reason`, `checked by name` | the law's own mode is not `by proof`; the assumption set of a law it calls, if any, is listed after it |
| `open` | `by proof` with no def, or a `todo()` in the proof |
| `failed` | the proof does not check, a test finds a counterexample, or a checker fails |

- Without `--judge`, `proved` and `proved assuming` carry the suffix `(main checker only)` (D.3).
- No rule in this document produces `proved` for a law with a non-empty assumption set. The gate (exit status 0, D.2, with `--require=LEVEL`, G.4.5) accepts a `proved assuming` law only when LEVEL allows its weakest assumption; the default `tested` accepts it when every assumption in its set is `proved` or `tested`.
- Statuses are not ranked or merged in the report; the report lists them all, so nothing is hidden (rule 2). Only the gate ranks them (G.4.5).

---

## D. The checker

### D.1 Phases

The checker runs after the unsafe-boundary check and before lowering (step 7 of §2.2; conflict F.2 #11). Requirement and satisfaction signatures are checked earlier, in step 5, because the meaning of `x[k]` depends on them.

1. **Parse.** The ordinary parser reads `law`, `requirement`, `satisfy`, the contract clauses and `by`.
2. **Elaborate the proposition.** Run the proposition's compile-time constructors (§3.2) to get a `prop` value. Resolve names. Type-check each side of each `eq` at `T`. Check the Q-P1 limits and C.5. Record the functions the proposition calls, and run the termination check on them.
3. **Check the proof term.** A bidirectional check of the `fn @` body against the proposition. It uses the normaliser (C.3) for every comparison, the rules of C.2 and C.4, and fuel. It records every lemma, hypothesis and axiom it uses.
4. **Run tests.** For `by test(D)`: evaluate the proposition over `D` with the same evaluator. The first failure is a counterexample.
5. **Discharge ordinary `requires` and record modes.** Run the C.3a fact computation and call-site `requires` discharge for ordinary functions, store each obligation's mode, domain and dependency set, and print the report. With `--emit-core`, write the core file for the second check (D.3).

The engine is the prototype's: each law, contract, satisfaction law and call-site `requires` becomes one obligation, next to the borrow obligations (§10). Borrow obligations are discharged by the built-in rules of `spec/borrow-checker.md`, and the report says `checked by borrow rules (§10)`. From M14 each function's borrow obligations also come with a certificate that `judge` re-checks (G.4.3).

### D.2 Inputs, outputs, failure report

**Inputs:** the expanded, type-checked and borrow-checked program (not the raw AST; this fixes `experiments/prototype/docs/prototype-results.md` §9 item 7); the prelude axioms; the fuel budget; the test limits and seed; the flags `--emit-core` and `--judge`.

**Outputs:** one record per obligation (text, plus the structured form of FR-21.4), containing the name, origin (law, contract, satisfaction, call), span, status, domain and dependencies; the core file, on request; the exit status (0: every obligation meets the gate level of G.4.5; 1: some fail, are open, or are below the gate level; 2: input errors), as in `obcheck_run`.

**Failure report**, with the fields of FR-21.3:

A mismatch, from a proof of `count_down_plus_one` (C.4) written as `return refl();`:

```
error[E5xx]: proof of law count_down_plus_one does not check
  law:        count_down_plus_one                  laws.sc:3
  step:       count_down_plus_one > return refl()
  span:       proof.sc:12:12
  expected:   eq(u32, count_down(n) + 1, 1)
  observed:   refl() needs equal normal forms; left is count_down(n) + 1 (stuck at match n), right is 1
  facts:      none
  hypotheses: none
  fix:        rewrite with count_down_zero(n) (C.2)
```

A termination failure, from `default => { return count_down_zero(n); }`, gives the call instead of `expected` and `observed`, because the types agree there:

```
error[E5xx]: recursive call in proof of count_down_zero is not smaller
  step:       count_down_zero > match n > default > return
  span:       proof.sc:7:29
  call:       count_down_zero(n)   argument 1: n, not smaller than n
  facts:      (n == 0, false)
  note:       n - 1 would be smaller under this fact (C.4)
```

A test failure gives the counterexample in place of `step`, `expected` and `observed`. Codes are taken from the E500 to E599 range of §15.2. A failure from running out of fuel names the function and the steps used (§3.2).

### D.3 What is trusted, and the second check

**Trusted when only the main checker runs:** the parser, the elaborator, the interpreter (normaliser) and the proof checker of D.1; the borrow rules; the ordinary-code `requires` judgment of C.3a (target: under 100 lines of C99; `judge` does not inspect ordinary code and does not re-check C.3a); the user checkers named in `checked by` results. The prelude entries (B.9) and every other assumption are not trusted silently: they appear in the assumption set of each law that uses them (C.6).

**Second check (`safec --judge`).** A separate program, `judge`, reads only the core file. The core file holds, for each law: the elaborated proposition; the fully explicit proof term (every `refl` annotated with its equation, every `rewrite` with its motive lowered from surface `rewrite`, every proof application desugared to unary `app(p, h)`, every `match` and `if` with its facts); the bodies of the functions the proposition unfolds (complete by construction because B.2 requires every unfolded function to live in the law's translation unit), in a small first-order core (integers of a stated width, `bool`, enum variants, fixed arrays and slices as values, `if`, `match` on literals, range `for`, calls); the law's assumption set; and the hash of `prelude/laws.sc` (B.9). `judge` has its own reader, its own evaluator (§4.1 and §7.1 semantics written again, independently), its own conversion check and its own termination check, and it recomputes each assumption set. It shares no source code with the compiler. Target size: under 2000 lines of C99.
- It prints `ALL PROOFS CHECK` when every `by proof` law is accepted by both checkers and both compute the same assumption sets. The line after it gives the number of laws that are `proved assuming`, and the union of their assumptions. `ALL PROOFS CHECK` says that the proofs check, not that nothing was assumed.
- Otherwise it prints `SOME PROOFS FAIL` and names each law that fails or is open.
- With `--judge`, a law is reported `proved` or `proved assuming` only when both checkers accept it. Without it, the status carries `(main checker only)` (C.6).

**Known gap, stated as Bend states its own:** the translation from SafeC to the core file is not checked. A wrong translation can prove a different statement. The core file is plain text, and the report prints each law's core statement, so a reader can confirm that it says what the law says. Because the two evaluators are independent, a difference in integer semantics between them shows up as a disagreement (the prototype review found such a difference in `laws.c`).

---

## E. Verifier design sketch

### E.1 Components

| # | Component | Stores | Prototype now | Missing |
|---|---|---|---|---|
| 1 | Evaluator (interpreter reuse) | values: integers with width and signedness, `bool`, `str`, tokens, enum variants, structs and arrays by value, read-only slices; call path; fuel counter | `vm.c` (integers, `bool`, `str`, `token`; fuel; call path). `laws.c` has a second evaluator with arrays and structs | one evaluator for compile-time code, tests and normalisation; aggregates in `vm.c`; semantics tied to lowering (§4.1, §7.1) |
| 2 | Term normaliser | hash-consed terms; neutral terms (variable, stuck call, stuck primitive); the fact list; fuel | none | everything (C.3) |
| 3 | Proposition elaborator | `Prop { kind: eq, imp; type; lhs; rhs; binders }`; the called-function set | none (laws are `bool` expressions) | `prop`, `eq`, `holds`, implication; Q-P1 and C.5 checks |
| 4 | Proof checker (main) | goal stack; hypotheses; facts; the recursion graph for C.4; the dependency set; holes | none | C.2 to C.6 |
| 5 | Test runner | domain generator, seed, limits | `laws.c` (enumerate up to 2^20, otherwise sample 1000 with a fixed seed; counterexamples) | moved onto component 1; `by test(D)` domains |
| 6 | Obligation generation | `Oblig { point, pred, span, origin, fact, wit, text, holds }` | `oblig.c` engine with predicate kinds; `borrow_oblig.c` (straight-line code and `if`; no loops or `match`); `range_oblig.c`; law obligations `P_USER` | kinds for proof laws, contracts, call-site `requires` and satisfaction laws; dependency tracking; per-function borrow certificates at M14 (G.4.3) |
| 7 | Requirement and satisfaction checker | requirement table; satisfaction table keyed by (requirement, arguments); bound functions | none | B.3, B.5; the `x[k]` desugaring |
| 8 | Core emitter and `judge` | core file; a separate checker | none | D.3 |
| 9 | Report printer | obligation records | `oblig_print`, the single printer; the gate in the default build | status words, dependencies, expected and observed terms, structured output (FR-21.4) |
| 10 | User checker host | registered checkers | `fn @`, `quote`, `$`, `token` parameters (Q48) | `by check(name)`; the `verdict` and `diag` types (B.6) |

### E.2 Build order

The prototype's milestones M1 to M6 are done (M5 is the obligation engine with borrow rules and tested laws). The proposed order continues from them:

| Milestone | Content | Pass condition |
|---|---|---|
| M7 | One evaluator (components 1 and 5). Laws run on the expanded, checked AST (`experiments/prototype/docs/prototype-results.md` §9 item 7) | the E4 tests pass on the unified evaluator; a law whose result differs between `u8` and 64-bit arithmetic gives the compiled program's answer |
| M8 | `law ... by test/assume`, status words, assumption sets, `prelude/laws.sc` (components 6, 9; B.9, C.6) | a missing `by` is an error; the report shows every mode; a law using a prelude entry is never reported `proved`; the prelude total and hash are printed |
| M9 | `requirement`, `satisfy`, `x[k]` on a user type (component 7) | `directory["John"]` compiles; a wrong signature in `satisfy` is rejected with the requirement named |
| M10 | Contracts: `ensures` as a tested law; `requires` as a call obligation with a run-time trap | the B.8 example reports `tested`; a failing `requires` traps |
| M11 | Normaliser, propositions, proof checker (components 2 to 4) | `count_down_zero`, `sorted_short` and `count_down_plus_one` are `proved` with empty assumption sets; a `default` arm whose `match` lists literals that the unfolded function does not is stuck; `def loop`-style self-proof is rejected by C.4; a proof that calls foreign code is rejected |
| M12 | Core emitter and `judge` (component 8) | `--judge` accepts M11's proofs; a hand-corrupted core file is rejected |
| M13 | User checkers (component 10) | a checker that returns a proof token gets `proved`; one that returns a pass gets `checked by` |
| M14 | Borrow certificates (components 6 and 8) | `judge` re-checks each function's certificate; a hand-corrupted certificate is rejected |

M9 can be built before M8, since indexing is the smallest case (indexing, rules.md B.7). M11 depends on M7: proofs must not use the evaluator that differs from the compiled program.

---

## F. Consistency with the decided spec

### F.1 Consistent

- `fn @` definitions and calls without `@` (§1.5, §3.1, Q20): proof defs and proposition constructors use them. `@` appears only in `fn @` definitions, and there is no other exception: `include` is a compile-time function, `fn @include`, called as `include(...)` (I.2), and the checker domain is named `lint` (B.6, G.4.4).
- Templates and `where` (§9.8, FR-22.2, FR-22.5): `where T: Ord` keeps its form. The body may use only the requirement's operations, and an instantiation without a satisfaction is rejected at the call, naming the constraint and the definition site.
- A constraint states a semantic property, proved or assumed, and the source says which (§9.8, FR-22.3, FR-22.7): the `by` clause.
- Q48 token parameters: `eq` and `holds` receive their expressions as `token` parameters (B.1).
- §8.4 `match`: proofs use it unchanged. `default` is present only on non-exhaustive matches (language §8.4); C.3 defines the facts for both the listed arms and the `default` arm.
- §8.5 and §9.7 `decreases(e)`: C.4 checks the measure, so a `while` or C-style `for` with one passes the termination check.
- Fuel (§3.2): the normaliser and the tests run under it, and running out of fuel never counts as success.
- Q46: floats are excluded from propositions and proofs (C.5).
- §7.1 indexing and absent keys: kept, through prelude satisfactions and the run-time `requires` check.
- §6.7 explicit receiver mode: satisfaction requires the same mode.
- REQ-21: the failure report carries the fields of FR-21.3.
- §0.3 and design rule 5: laws, requirements and proofs are erased. Only `requires` checks are lowered, as C99 traps.

### F.2 Conflicts and gaps found, with suggested resolutions

1. **§1.4 keywords.** `law`, `requirement`, `satisfy`, `requires`, `ensures` and `by` are not reserved. *Resolution:* make them contextual words, recognised only at the start of an item or after a signature, as the prototype already does for `law` and `over`; or add them to §1.4. Recommended: contextual. Separately, `test` is reserved with meaning TBD (§1.4, Annex B), and `by test(D)` gives it one; if a unit-test form later wants `test`, the mode is renamed.
2. **§3.2 compile-time values** are types, integer and `bool` constants, `str` and syntax nodes. Propositions need `prop`, and evaluating `sort(xs)` needs structs, enum variants, fixed arrays and read-only slices by value. *Resolution:* add `prop` and these value aggregates to the §3.2 list (`laws.c` already evaluates arrays and structs).
3. **§9.7** says ordinary functions are not checked for termination. Proofs need a check. *Resolution:* add to §9.7 that proof defs, and functions that a proposition unfolds, take the structural check of C.4, and that a function that fails it is recorded as a termination assumption. Fuel stays for all other compile-time code. This also settles F2 for proofs.
4. **§4.2 and FR-20.1**: a constructor's arguments are types, constants or lifetimes, but `eq(T, a, b)` takes expressions over free variables. *Resolution:* propositions are a kind of their own (`prop`), not `type`. Their constructors take `expr` tokens (Q48). Say so in §4.2.
5. **§6.7 against §4.2, Q26 and Q28**: §6.7 writes the receiver as `self: &Circle` and `self: ^T`, but §4.2 says `&x` and `^x` are expressions only, and that borrow types are written `ref(_, T)` and `mut(_, T)`. *Resolution (decided 2026-12-02):* `&T` and `^T` are type sugar in §4.2 for `ref(_, T)` and `mut(_, T)`, with the lifetime elided; a named lifetime needs the constructor form `ref(a, T)`. `&x` and `^x` stay the expression forms (Q26). So `self: &Circle` in §6.7 is consistent with `self: ref(Circle)`, and the prefix form `self: ref Circle` is also valid. This document uses `ref(T)`. This decision resolves findings C18 and I8 of the review of `spec/language.md`, and FR-20.6 now says that the constructor call is canonical.
6. **§4.6 against §4.8**: a function type is written `(A, B) -> R` in §4.6 and `fn(i32) -> i32` in §4.8. Implication uses the function type. §4.2 also writes `ptr(fn(i32) -> i32)`. *Resolution:* use one spelling; this document uses §4.6's, `(P, Q) -> R`, and never `fn(...)`. Implication is right-associative: `(P) -> (Q) -> R` is `(P) -> ((Q) -> R)`.
7. **§9.8 example** `quote {{ if a > b { a } else { b } }} where T: Ord` applies `>` to an abstract `T`, but no rule binds operators to a requirement other than indexing. *Resolution:* either `Ord` binds `<`, `>`, `<=` and `>=` through its `lt`, as `Index` binds `[]`, or the example calls `lt`. Recommended: bind the operators, since §7.1 already treats `[]` this way.
8. **§9.8 `where` for several parameters**: only `T: Ord` is shown. *Resolution:* allow `where Index(T, K, V)`, with `T: R` as sugar when there is one parameter.
9. **§8.4 patterns**: the earlier draft had no binding patterns. *Resolution:* language §4.3b now defines payload bindings in `match`. Induction over constructors still lacks a smaller-term rule for a payload; until it is added, the minimum induction is over unsigned integers and slices (C.4).
10. **FR-22.7** names two modes, proved and assumed. The prototype and this draft add *tested over a stated domain*. *Resolution:* treat `tested` as `assumed` with recorded evidence, so FR-22.7 is unchanged, and add a sentence to FR-22.7 saying that the report names the domain. Or amend FR-22.7 to three modes.
11. **§2.2 processing order** has no step for laws and proofs. *Resolution:* "check laws, contracts, satisfactions and proofs" is step 7 of §2.2, before lowering (step 8), and "requirement and satisfaction signatures" are checked in step 5.
12. **§9.8 points to `spec/proofs.md`**, which is a placeholder. *Resolution:* point §9.8 to this document, or move parts B to D into `proofs.md` when they are accepted.
13. **Prototype law form** `law NAME over T [in lo..hi] { expr }` (labelled a guess in `experiments/prototype/docs/prototype-results.md` finding 3) differs from `law name(x: T) -> holds(expr) by test(lo..hi);`. Not a spec conflict. *Resolution:* migrate in M8.
14. **Floats in laws**: `laws.c` evaluates `f32` and `f64`, but Q46 excludes floats from compile-time code. *Resolution:* laws over floats are not allowed until a decision says otherwise. If they are wanted later, they are `by test` only, evaluated with the lowering's float semantics, and never used in a proof.
15. **Coherence and visibility** (§6.6, §6.7, rules H.2, H.3): a private satisfaction in one unit and a different one in another could give one generic instantiation two meanings. *Resolution:* a satisfaction is legal only in the unit that declares its type (H.3), and two satisfactions with the same requirement and arguments are an error (H.2).
16. **Q48 wording**: settled. Language §3.5 and Q48 now state that every syntax-refined parameter (`token`, `expr`, `stmt`, `decl`, `type`, `ident`) is unevaluated, so `expr` and `token` parameters behave the same way. Whether a `token`-typed argument is passed as its value is B.1's recommendation.
17. **§3.1 `fn @` is "run by the interpreter"**, but a proof def is checked and never run (C.1). *Resolution:* add to §3.1 that a `fn @` whose result is a `prop` is a proof def, checked by part C and never run.
18. **§3.1 one name, one kind**: a law and its proof def share a name. *Resolution:* say in §3.1 that a law and its proof def are one entity (C.1).

Applied in `spec/language.md` (see the Refinement log): #1 (§1.4), #2 (§3.2), #3 (§9.7), #5 (§4.2, §6.7), #6 (§4.2, §4.6, §4.8), #8 and #10 (§9.8), #11 (§2.2), #12 (§9.8, §9.9), #17 and #18 (§3.1). Still open: #7 (operators on `Ord`), #9 (payload bindings exist in §4.3b, but no smaller-term rule for a payload), #13 and #14. #15 and #16 are settled.

---

## G.0 Decision: Q-P1 is option B (dependent types)

Decided by the user: propositions may mention values in types, so Q-P1 is option B. Consequences, which the rest of this document follows:

1. **Traits are a small delta over the rule engine.** A requirement such as `Ord(T)` is a proposition with a type parameter. A satisfaction `satisfy Ord(i8)` is a proof of that proposition. The separate requirement and satisfaction forms of B.3 and B.5 reduce to propositions and their proofs. F.2 #7 (`Ord` binding the comparison operators) and F.2 #8 (`where Index(T, K, V)`) become ordinary propositional arguments.
2. **Dispatch and coherence stay outside the proof.** A proof says an implementation exists; it does not say which one a call uses, and it does not forbid two. Two rules are needed on top of the proposition checker: a dispatch rule that selects the implementation at a call, and a coherence rule (rules H.2, H.3) that rejects a second satisfaction for the same type and requirement. These are not propositions.
3. **Erasure is a separate concern.** Propositions and proofs are erased before lowering. Anything that needs an operation as a run-time value (a trait object, a monomorphised generic that stores a function) must receive it as an ordinary argument, not through a proof.
4. **The trusted core grows.** The normaliser must now reduce terms that appear inside types and decide equality of type-level terms. The draft's claim that the core "has no arithmetic rules" (G.2) still holds, but type-level equality is new and must be specified before M7 (see G.2 below, and the new open item G.5).

What B does not change: C.3 (definitional equality, with the fact model for `match` defaults), C.4 (induction over recursive proof defs), B.9 (the prelude as the list of trusted assumptions), and D.3 (the second check).

## G. Open questions

### G.1 Q-P1: which features a proposition may use

- **A. First-order over value types.** Parameters are universally quantified, written as the law's parameters. Propositions are built from `eq`, `holds` and implication. They may call pure functions over integers, `bool`, enums, structs, fixed arrays and read-only slices. No floats, no pointers, no existentials, and no propositions stored in data.
- **B. A plus existentials.** An `exists` constructor whose proof is a witness paired with a proof (Bend's `exs`). This needs a pair whose second part has a proposition type.
- **C. Dependent types** (candidate F9), as Bend has (`Vec(A, 1n+n)`).

**Decided: B (G.0)**, so propositions may mention values in types. Option A was the earlier recommendation: it covers indexing, `Ord`, sortedness and contracts, needs no change to the type system beyond `prop`, and keeps the core small. Its reasons are kept as the record of the alternative.

### G.2 Q-P2: what equality means (decided: A)

- **A. Definitional.** `refl()` is accepted when both sides have the same normal form under the interpreter (C.3). `eq` is a proposition whose only proof is `refl`, and `rewrite` uses it.
- **B. Propositional with explicit steps.** Every equality is a chain of steps, each justified by a fixed axiom list, and the chain is checked.
- **C. A plus built-in decision procedures** in the core (for example, ring normalisation for wrapping integers).

**Recommendation: A.** The reasons:
1. The interpreter has to exist anyway (§3.2, Q3), so A adds no new semantics to trust. The core becomes "evaluate both sides, compare", which a reader can audit.
2. It is Bend's `{==}`, so its use with recursive proof defs is known to work.
3. The second checker can do the same thing independently: evaluate, compare. That is what makes D6 cheap.
4. B makes every proof longer and moves the trust into the axiom list. C makes the core larger.

The cost of A: identities on neutral integers (`x + 0 == x`) are not definitional. They become prelude entries (B.9): `by test(all())` at narrow widths, `by assume` otherwise, one mode per entry, listed in the assumption set of every law that uses them. A decision procedure can be added later outside the core, as a user checker that returns proof terms (B.6), without growing the core.

The risk of A: definitional equality is only as correct as the evaluator. The prototype's law evaluator did not match the compiled program. This is why M7 comes before M11, and why `judge` has its own evaluator.

### G.3 Q-P3: how induction is expressed (decided: C)

Decided by the user: C, both. Induction principles are library functions (option B), and each is proved with the recursive proof defs of option A. Under Q-P1 option B, a motive may be a proposition-valued function, so the earlier reason against B no longer applies (the text below that said otherwise is superseded).

- **A. Recursive proof defs.** The recursive call is the induction hypothesis, under the structural check of C.4 (Bend).
- **B. Induction principles as library functions**, for example `fn @induct_u32(motive, base, step)`. The motive is a function from a value to a proposition, which Q-P1 option B allows (the draft's earlier note that option A excludes it is superseded).
- **C. Both,** with B's principles proved in the library by A.

Recommendation (superseded by the decision above): A was the recommendation under the earlier Q-P1 option A. Its reasons still hold for the recursive part of C.

### G.4 Other open items

Decided (user accepted the recommendations, 2026-12-02):

**G.4.0 Coherence and visibility of satisfactions** (F.2 #15; rules H.2, H.3). A satisfaction has the visibility of its type. Primitive types are satisfied only in the prelude. Foreign (C) types need a struct wrapper in SafeC before they can be satisfied. H.a is "no" (H.3). The same-unit rule of H.3 applies.

**Copy(T)** (decided 2026-12-02). `Copy` is a prelude requirement with no operations. The compiler satisfies it for primitives, `ptr(T)` and `gc(T)`, and for arrays, structs and enums whose parts are all copyable; a type containing `own` is not copyable. User code may not write `satisfy Copy`, so the prelude is the only satisfier (H.2, H.3). The same definition serves E512 on copying an abstract T (language 9.8), `old(x)` (G.4.6) and match payloads (Q50).

**G.4.1 Refinement of contracts.** A satisfying function may refine a contract only within what B.5 allows. It adds no extra promise.
- A bound `requires` must be implied by the requirement's `requires` (a weaker one is fine). A bound `ensures` must imply the requirement's `ensures` (a stronger one is fine).
- A satisfaction adds no law, `requires` or `ensures`. Its only extra lines are the modes B.5 already names.
- Conflict to fix in B.5: it says nothing about extra clauses. Add: "any clause beyond these is an error".

**G.4.2 Loop invariants.** None. Loops are proved as recursive proof defs over the loop's recursion (C.4).
- There is no `invariant` clause. A loop property is proved by induction on a recursive `fn @` (C.4).
- A function that a proposition unfolds may contain a range `for` (section 8.5). The normaliser unfolds it as recursion over the range.
- If it unfolds a `while` or C-style `for` that has no verified `decreases(e)` (language §8.5), the law records "termination of f" (C.4, C.6) and the law is an assumption.
- Conflict to fix in C.3: its call-unfolding rule names only `match` and `if`. Add range `for`.

**G.4.3 Borrow certificates.** The borrow checker emits a certificate per function, and `judge` re-checks it. Milestone M14, after M13.
- A certificate lists each borrow obligation (section 10) with the rule applied and its premises.
- It goes into the core file (D.3). `judge` re-checks it with its own rules.
- Before M14 the borrow rules stay trusted (D.3). At M14 the trusted core grows, and the size target in D.3 is set again when M14 is planned.
- Conflicts, applied in the sections above: D.1 "discharged by the built-in rules" (add the certificate); E.1 component 6 (`borrow_oblig.c` handles no loops or `match`, so those have no certificate yet); E.2 (add M14, which needs M12).

**G.4.4 Checker API.** Checkers register by name. The result type a checker returns is `verdict`, and `diag` is the message type (B.6).
- A checker is registered under the name used by `by check(name)` (B.6). Names are unique.
- Built in: `verdict` and `diag` (B.6, D.2, FR-21.3). A checker only returns them.
- Built in: `lint` for whole-declaration checkers (B.6). It returns only `verdict` and `diag`.
- Not built in: `gen`. A checker may not emit code (FR-20.5). Generation stays with `quote` and `$` (section 3.2).
- Naming: the separate verification program is `judge` (D.3, `safec --judge`). `verdict` is only the result type, so the two words no longer clash.
- Conflicts, applied in the sections above: F.1 "`@` appears nowhere else" is settled by naming the domain `lint` and calling `include(...)` with no `@`, so `fn @` definitions are the only use of `@`; FR-20.5 forbids `gen` for checkers.

**G.4.5 Gate strictness.** `--require=LEVEL` fails the build when any obligation is below LEVEL. Levels, strongest first: `proved`, `tested` (and `runtime`, ranked at the same gate tier), `assumed`. The default is `tested`.
- An obligation's level is the weakest of its own status and its assumption set (C.6). `proved assuming: a` has the level of `a`.
- `tested over D` is `tested`. A run-time `requires` check (`checked at run time`, B.4) is `runtime`, ranked with `tested` (accepted by default `--require=tested`, rejected by `--require=proved`). `assumed: reason`, `checked by name`, and `termination of f` are `assumed`.
- `open` and `failed` fail at every level. A below-level obligation exits 1 (D.2).
- Consequence: the default build accepts `proved`, `tested`, and `runtime` obligations and rejects `assumed` ones. A project that wants full proofs passes `--require=proved`; one that wants no gate passes `--require=assumed`.
- Conflicts, applied in the sections above: C.6 "Statuses are not ranked" (only the gate ranks; reword). C.6 "the gate accepts `proved assuming`" and D.2 "exit 0: every obligation holds in its stated mode" (reword to "exit 0: every obligation meets the gate level").

**G.4.6 `old(x)` and static `requires`.** `old(x)` in `ensures` is allowed for a `mut` parameter and gives the value at entry. `requires` is discharged statically at each call site by the C.3a judgment.
- `old(x)` appears only in `ensures`, for a `mut` parameter of copyable type (no `own`; C.5 still bars `ptr` and `gc` values from proofs).
- At a call, `requires` with arguments substituted is checked by `G |- req ==> b` (C.3a). If `b = true`, it is `proved` and no run-time check is emitted.
- If `b = false`, it is a compile-time error; otherwise it is a run-time check (`checked at run time`, level `runtime`, G.4.5).
- Conflicts, applied in the sections above: B.4 "no call is reported as proved" and "static discharge is open" are replaced by this rule. C.5: a function that writes through `mut` cannot be unfolded, so an `ensures` using `old(x)` on it is checked by `test`, `assume` or `check`, not `by proof`. C.3: facts exist for proof defs only, and D.1 step 3 must run on calls.

**G.4.7 Existentials.** A prelude dependent pair `exists(x: T, P(x))`, with intro and elim laws listed in the prelude (B.9).
- `P(x)` is a `token` (B.1). `exists_intro` takes a witness `w` and a proof of `P(w)`. `exists_elim` takes a proof of `exists` and a function `(x, h) => q` that proves `Q`, with `x` not free in `Q`.
- Both are prelude entries, so any law that uses them is `proved assuming: exists_intro` (C.6), never plain `proved`.
- The pair is erased (G.0 item 3). It exists only in propositions; no run-time code extracts the witness.
- Conflict to fix in B.2: "no proposition is stored in data" was written for Q-P1 option A. Restate it as: propositions may appear in types, but no run-time data holds a proof value. G.0 supersedes the old premise.
- Conflict to fix in C.2: `(x, h) => q` is a term form; name it in C.2.

**Still open:** none in G.4. The conforming edits to `spec/language.md` are applied and listed in the Refinement log (items 24 and after).

---


### G.5 Type-level equality (required by Q-P1 option B)

Under option B a type may contain a term, so the checker must decide when two types are equal. This subsection proposes the rules. It is a draft until the user accepts it, and it must be settled before M7.

**G.5.1 Terms allowed inside a type.** A type argument is a term of the C.3 language: literals, value parameters, primitive operations of §7.1, and calls to pure `fn` definitions. It may not contain `unsafe`, `foreign`, allocation, `mut` writes, `var` globals, or floats (the same exclusions as C.5). Type constructors (for example `Vec(A, n)` or `Array(T, N)`) are ordinary type-level functions that return a type.

**G.5.2 Type equality.** Two types are equal when they have the same type constructor and their term arguments are equal under C.3 (normal form, compared structurally up to renaming). Two primitive types are equal only when they are the same name. No subtyping is added.

**G.5.3 Value-dependent calls.** A type that contains a call is normalised before comparison, using the facts in scope (C.3). The call is unfolded when C.3 allows it. If it stays neutral, the type is compared by its written form (the call, with normalised arguments). Two neutral types are equal only when their written forms match exactly; the checker never proves a neutral type equal to another by an arithmetic rule. Such a rule would be a prelude law (B.9), not a type-checker step.

**G.5.4 Failure.** A type comparison that needs a term with no normal form (trap or fuel) is reported as "type not comparable", not as a type mismatch. The user sees which call did not reduce.

**G.5.5 Effect on the trusted core.** G.5 adds no arithmetic. Type equality uses the same normaliser as C.3, so the trusted core grows only by the type-argument syntax and the constructor unfolding. The normaliser needs fuel for type-level unfolding too.

**Decisions (user):**
1. Decided: type constructors take value arguments only through pure `fn` calls by default. `@` compile-time functions may also be allowed, but only when opted in by a compiler flag or a pragma in the file. Consequences:
   - Default builds keep G.5.5: the normaliser's input stays in the C.3 term language, and the checker never runs compile-time code while comparing types.
   - An opted-in build puts compile-time execution into the trusted core for the types that use it. The proof report must list that opt-in, like any other assumption (D.2, B.9), so a reader sees which guarantee depends on it.
   - The flag and the pragma are open details: the flag name, whether the pragma is per file or per type constructor, and whether a file with the pragma may be imported by a default build. The draft recommends per type constructor, so the trust cost stays local.
2. Decided: reject. A neutral type where equality is needed is an error that asks for a fact. The checker never guesses equality of neutral types (G.5.3).
3. Decided: G.5 stays in `spec/rules.md` until M7.

**Decisions recorded from the user's answers (2026-12-02):**
- The opt-in for `@` functions in type constructors is a pragma, per type constructor (not per file).
- A default build may import a file that opts in. The trust cost stays with the type constructor that uses it, as the proof report shows.
- G.5 is accepted as drafted (G.5.1 to G.5.5), with the decisions above.

## H. Dispatch and coherence (required by G.0, items 2 and 3)

Traits are propositions (G.0). A proof says that an implementation exists; it does not say which one a call uses or forbid a second one. This section adds those two rules. They are not propositions and are not checked by the proof checker.

**H.1 Satisfaction.** A satisfaction of a requirement `R(T1, ..., Tn)` is a proof term `p` of the proposition, together with the operations it names (the signatures in B.3). A satisfaction is the unit of dispatch: it is what a call selects.

**H.2 Coherence (rule C1).** For each requirement `R` and each tuple of concrete type arguments, at most one satisfaction may exist in the whole program. A second one is an error. Two proofs of the same proposition are not a conflict in logic, but they can name different operations, so the choice of one must be fixed.

**H.3 Where a satisfaction may be written (same-unit rule).** A satisfaction is legal only in the unit that declares the type it names. This is the same-unit rule. The requirement's unit is not a second legal place (open item H.a). It keeps every method visible where its type is written, and it means C1 can be checked when the unit is compiled, not at link time. Other coherence options are not adopted here.

**H.4 Dispatch (rule D1).** A call to an operation of a requirement is resolved at compile time, at each instantiation (language 9.8), by:
1. substituting the concrete type arguments into the call's requirement;
2. finding the unique satisfaction for that requirement and those arguments (by C1, it exists and is unique);
3. calling the operation the satisfaction names.

A generic function that calls `R` operations is resolved at each instantiation, not at its definition. If no satisfaction exists for an instantiation, the error is reported at the call site, with the requirement and the type arguments that failed.

**H.5 Method-call syntax (decided 2026-12-04).** A method call `c.m(args)` is sugar for the qualified call `C.m(adj(c), args)` to the method declared `fn C.m` in the unit that declares `C` (language §6.7); there is no synthetic built-in requirement. Uniqueness is enforced by §6.7's duplicate-declaration rule, visibility by `pub` (§6.6), receiver adjustment by §6.7's receiver table (respecting deref-borrowing in §7.2, deep `const` on `own(T)`, and E001 on `^gc(T)`), and contracts by B.4 as an ordinary call. Calling `x.m()` on an abstract type parameter `T` is an error: only operations listed in `T`'s requirements are in scope. H.2 and H.4 apply to source requirements only.

**H.6 No run-time dispatch.** Because propositions and proofs are erased (G.0, item 3), there are no trait objects and no run-time choice of implementation. An operation that must be chosen at run time is passed as an ordinary argument. A design for trait objects is **TBD** and is not part of M7.

**H.7 Proof report.** A failure of C1 or of D1 is reported with the two satisfactions (or the missing one), their units, and the requirement's arguments. A method-call failure reports `C.m`, its declaring unit, and the receiver mode. The proof report lists every satisfaction the proof used, so a reader sees which implementation a guarantee depends on.

**H.8 Worked example.** `requirement Ord(T) { lt(T, T) -> bool; ... laws }`. In the prelude unit `prelude/ints.sc`: `satisfy Ord(i8) { ... }` (primitive types are satisfied only in the prelude, G.4.0). In unit `user.sc`: `satisfy Ord(i8) { ... }` is an error under H.3 (the type is not declared in `user.sc`), and a second satisfaction in `prelude/ints.sc` is an error under C1. A call `max(a, b)` with `a: i8` resolves at the instantiation to the satisfaction in `prelude/ints.sc` (H.4).

**Open under H:**
- H.a: whether a satisfaction may also live in the unit that declares the requirement (a second legal place, which would need a rule for C1 across two units). The draft recommends no.
- H.b (decided): C1 cannot be turned off. D1 reports every matching satisfaction as an error, not only the first.

## I. Library rule patterns (decided by the user)

Common rule patterns are written once as library functions in SafeC, and user proofs include them. A pattern is a `fn @` proof def or a law, so it has the same checking as any user proof.

**I.1 What a library pattern is.** A pattern is a proof def that takes a motive (a proposition-valued function, allowed by Q-P1 option B), the parameters it needs, and returns a proof of a general proposition. Induction principles (G.3 option B) are the first patterns. Others, to be written as needed: congruence over a constructor, case analysis on a `match`, and the reflexive and symmetric closure of `eq`.

**I.2 Inclusion.** A user proof includes a library pattern with the same `include` call as any other library code (`include("std/induct.sc")`, path to be decided with the module rules). `include` is a compile-time function, `fn @include`, and its calls carry no `@` (§1.5). Inclusion brings the pattern's declarations into scope; it does not copy text.

**I.3 Checking.** A pattern's own proof is checked once, when its library is compiled, by the checker of section D. A user proof that applies a pattern checks only the application: the motive, the arguments, and the result type. The pattern's proof obligations appear in the proof report as the pattern's name and its unit.

**I.4 Trust.** A pattern proved by the checker adds nothing to the trusted core. A pattern that relies on a prelude law (B.9) lists that law in its own assumption set, so a user who applies it sees the assumption in their report.

**I.5 Decided.** Library proof patterns are found by the same `include` search as code (language.md Q2). The quoted form, `include("std/induct.sc")`, searches the including file's directory, then the `-I` directories, then the system directories. The bare form, `include(std/induct.sc)`, searches the `-I` directories, then the system directories. The same two orders hold for `cinclude("file.h")` and `cinclude(file)`. Zig's `@import` uses named modules from the build graph; it is not adopted here, because it needs a build system, which SafeC does not define. A pattern is specialised only by applying it, never by re-proving it: a user instantiates the pattern's motive and arguments, and the checker checks that application (I.3).

## Annex S. Survey summary and sources (from the earlier version of this document)

| Tool | How properties are stated | Check | Trait handling | Unsafe code |
|---|---|---|---|---|
| Kani | `#[kani::proof]` harnesses; `#[kani::requires]` and `#[kani::ensures]` (experimental, `-Z function-contracts`) | CBMC, a bounded model checker (SAT); counterexamples | Stubbing of trait methods by fully qualified name; contracts not documented for traits | Aimed at unsafe code; `modifies` must be explicit for raw pointers |
| Prusti | `#[requires]`, `#[ensures]`, `#[invariant]`, `body_invariant!`, `#[pure]` | Viper and Z3; modular per function | `#[extern_spec]` for trait methods; `#[refine_trait_spec]` to refine; a refinement must be implied by the trait's contract (behavioural subtyping) | Limited; no dynamic trait objects |
| Creusot | `#[requires]`, `#[ensures]`, `#[invariant]`, `#[variant]`; Pearlite specification language | Why3, then SMT solvers | Each trait is a WhyML module; the orphan check gives at most one impl per type (the team reports this for 0.10.0; unverified date) | Targets safe Rust; `#[trusted]` escape |
| Flux | Refinement types in signatures (`#[flux::sig]`, `#[spec]`) | SMT, Z3; refinements inside bodies inferred | Not documented in the sources | Encapsulates unsafe behind refined APIs |
| Verus | `requires`, `ensures`, `invariant` inside `verus!`; spec, proof and exec modes | Z3 (SMT) per function | An impl may add `ensures` but not `requires`; inherited clauses cannot be removed; `external_trait_specification` for library traits | Does not verify `unsafe` code |
| `verifier` crate | `assume`, `assert`, `nondet`, `reject`, `report_error` (the RVT annotation API) | None itself; KLEE or Crux-mir does the work | Not applicable | Not documented |

Results used above:
1. Every tool that proves trait properties has a rule for implementations (Prusti: behavioural subtyping; Verus: an impl may not add `requires`). This is the source of B.5's contract rule.
2. The Flux paper reports that loop annotations were 9 to 14 percent of lines in Prusti, and zero in Flux, for the loops it studied (G.4, loop invariants).
3. Prusti's issue tracker documents unsound checks (refinement; `#[pure]` on `Cell::get`). This is why the status of every claim is stated (A, D4).
4. The RVT `verifier` API models a test over a constrained domain (`nondet` plus `assume`). That is the `by test(D)` mode, not a proof.

Sources. Local: `research-docs/bend2.md` (Laws and Proofs; Recursion and Termination; the `--verdict` paragraph; Under the Hood); `research-docs/rust-spec.md` ("Trait implementations", "Trait implementation coherence"). Web, as cited in the earlier survey: Kani reference and RFC 0009 (model-checking.github.io/kani); Prusti (pm.inf.ethz.ch; prusti-dev issues #834, #1022, #1313); Creusot (creusot.rs, guide.creusot.rs); the Flux paper (arXiv 2207.04034) and the Flux Book; the Verus guide (verus-lang.github.io); RVT annotations (project-oak.github.io/rust-verification-tools); crates.io `verifier` 0.1.0. Two dates in the survey (the Creusot 0.10.0 devlog, "Dbggr 2026") were not confirmed by a primary source.

---

## Refinement log

1. C.3: case refinement rewritten with facts as (term, value) pairs; the `default` arm adds exactly (`x == c`, false) for each literal listed in that `match`, and nothing else; the normaliser takes a stuck `match`'s `default` arm only when every listed literal is covered by such a fact.
2. C.3: added the fall-through rule (`if c { ... return }` with no `else` gives (`c`, false) after it), which `is_sorted` in B.8 needed and the draft did not state.
3. C.3: the call-unfolding rule now says "reaches a `return` without getting stuck", so it matches the `count_down` check.
4. C.4: `count_down_zero` is checked line by line in a table against C.3 and C.4; the misleading comment "goal becomes" is removed.
5. B.9 (new): the prelude is one fixed file, `prelude/laws.sc`; each entry has a reason; the tool prints the total and the file hash; changing an entry needs review.
6. B.9: the core proves an integer identity only when both sides reduce to the same term under wrap-around (closed terms, or the same neutral term after unfolding); `x + 0 == x` is a prelude entry; a case split cannot replace it because of the required `default` arm.
7. B.9 and C.3: the draft gave one prelude law two modes (`assume` and `test(all())`); now each width is a separate entry with one mode.
8. B.2: chose hypothesis parameters (propositions as parameters of laws, proof defs and literals inside proofs), because implication is already used by `Ord.transitive`, contracts and the C.2 application rule; encoding hypotheses as `bool` would have removed `absurd` and broken those. Passing, normalising at the call, and erasure are specified.
9. C.4: `sorted_short` rewritten with a hypothesis parameter instead of returning a closure.
10. C.4: added a worked `rewrite` example, `count_down_plus_one`, checked step by step; `rewrite` is kept in C.2.
11. C.6: added status words; `proved` requires an empty assumption set, otherwise `proved assuming: ...`; assumption sets are transitive and include prelude entries and `termination of f`.
12. B.2, B.6, B.8, D.3: every place that said `proved` now follows C.6; B.8's dependent-law line uses `proved assuming`.
13. D.3: the prelude is no longer "trusted"; it is reported. `judge` recomputes assumption sets and checks the prelude hash; `ALL PROOFS CHECK` is followed by the assumption summary.
14. D.2: the failure report was wrong (expected and observed types agree for a non-smaller recursive call); replaced with a correct mismatch report and a separate termination report.
15. B.4: removed "discharged when a proof is given", since the minimum has no syntax for it; "provably false" now means "evaluates to false with constant arguments".
16. B.1: `expr` parameters replaced by `token` (Q48 says `expr` parameters are evaluated); token-valued arguments passed as values (recommended).
17. B.6: `decl` is the existing §3.5 token category; the checker parameter is no longer named `law`.
18. B.7: top-level `const n = directory["John"];` violated §6.4; moved into a function taking `ref(Directory)`, with the `x[k]` rule for a `ref(T)` receiver.
19. C.1, C.2: proof def bodies limited to C.2 forms; `if`, not `when`, splits cases in proofs, with the reason.
20. C.4: loops in functions that a proposition unfolds: range `for` passes, `while` and C-style `for` record a termination assumption; lemma cycles are errors; hypothesis arguments are not size-compared.
21. F.2: added #16 (Q48 wording), #17 (§3.1 says `fn @` is run), #18 (law and proof def share a name); #1 notes that `test` is reserved; #5 notes the `ref Circle` prefix form; #6 notes `ptr(fn(i32) -> i32)` in §4.2 and the associativity of `->`.
22. Syntax audit (task a): `const`/`var`, `fn @` with `name(args)` calls, `ref(T)`/`mut(T)`, `match` with `default`, `[]T`, `xs[1..]`, `.len`, `//` comments and function literals agree with spec/language.md; the forms that did not are fixed above (`expr` parameters, the top-level `const`) or recorded in F.2 (#1, #5, #6, #16 to #18).
23. E.2: M8 and M11 pass conditions now test the status rule, the prelude report and the `default` arm rule.

Round of 2026-12-02, applying decisions D1 to D6 and the findings of the review of `spec/language.md` (finding ids in brackets). Decisions first:

24. D1: `include` is a compile-time function, `fn @include`, and is called `include(...)`; `@include` is replaced in F.1 and I.2 (and in `requirements.md`); I.5 uses `include`.
25. D2: the checker domain is `lint`, not `@lint` (F.1, G.4.4); the only use of `@` is the `fn @` definition.
26. I6 (user decision): compile-time function arguments are unevaluated syntax; the builtin `eval(e)` gives a value when needed (language 3.5, Q48). I19 (user decision): `fn @name` is a plain compile-time function that the compiler runs; it is not monomorphised and does not match types; the call is replaced by the returned token stream. Template generics are not yet defined (language 9.8, FR-22.1 TBD).
27. Templates (user decision): a template is a compile-time function whose value parameters are evaluated once at the call; its body is checked once at definition (E512 for disallowed operations); each call is spliced in the first implementation; instantiation strategy is an implementation detail; type arguments are explicit; Copy, operators, constant parameters and generic structs stay TBD (language 9.8). H.4 no longer says monomorphisation.
26. D3: `&T` and `^T` are type sugar for `ref(_, T)` and `mut(_, T)`; F.2 #5 records that this resolves [C18] and [I8]; B.3 notes the receiver spelling.
27. D4: tagged unions are defined in `spec/language.md` §4.3b; [I12] points enums there; the C.4 and F.2 #9 notes on tagged-union induction are unchanged (H13).
28. D5: `x[k]` is defined through `Index`, `IndexRef` and `IndexSet` in §7.1 [C13]; B.7 points to it.
29. D6: include search has two orders (quoted, bare), for `include` and `cinclude` [C19] [I2]; I.5 restated; note on Zig's `@import`.

Findings applied in `spec/language.md`:

30. [C1] new §9.9 lists the forms and points here; the TBD in §9.8 is replaced. [S3] §9.8 no longer points to `proofs.md` for the syntax.
31. [C2] §9.7 states the structural termination check for unfolded functions and proof defs.
32. [C3] §4.8 type equality follows G.5.2 to G.5.4.
33. [C4] §4.2 states the default (pure `fn` only) and the per-constructor pragma opt-in listed in the proof report; the pragma name stays open.
34. [C5] §4.3 array length `N` is a G.5.1 term.
35. [C6] §3.2 compile-time values add `prop`, the existential pair, structs, enum variants, fixed arrays and read-only slices.
36. [C7] §6.7 and §6.6: a method is declared in the unit that declares its type; primitives only in the prelude.
37. [C8] §6.7 and §7.5: method-call syntax follows H.5; Q49 and Annex B updated.
38. [C9] settled by D1 and D2; §1.5 is unchanged.
39. [C10] §4.2 and Annex B no longer say the checkers are TBD; B.6 cites G.4.4.
40. [C11] §9.8: `where T: R` is sugar for `where R(T)`; several parameters written in full. The operator question stays open.
41. [C12] §9.8 lists the four discharge modes and the C.6 status words; FR-22.7 amended.
42. [C14] §13.3: a C aggregate cannot carry a satisfaction; a struct wrapper is required (G.4.0).
43. [C15] §1.4 lists the contextual words and the use of `test` in `by test(D)`.
44. [C16] §2.2 adds the checking step and the signature checks.
45. [C17] §3.1 states the proof def and the shared name of a law and its proof def.
46. [C18] receiver spelling settled by D3 (§4.2, §6.7).
47. [C20] new §15.3: gate level, exit status, `--judge`, E5xx range; the code numbers are not assigned.
48. [I1] §2.1 states both include forms and `cinclude`.
49. [I3] §1.4: duplicate `const` removed, `pub` taken out of the TBD sentence, reserved words with no meaning listed in Annex B.
50. [I4] §2.4 refers to §2.3 for the entry point.
51. [I5] §3.5 example uses `.len` and `[3]i32{...}`; the self-reference is removed.
52. [I6] Q48 cites §3.5 correctly; whether an `expr` parameter is evaluated stays open (F.2 #16).
53. [I7] function types are written `(A, B) -> R` in §4.2 and §4.8; `->` is right-associative.
54. [I8] Q23 says `&x`; Q49 and §6.7 use one receiver spelling.
55. [I10] §4.1: `void` is a return type and the pointee of `ptr`.
56. [I11] Annex C struct grammar allows a missing last comma.
57. [I13] §6.1: a type that contains `own(T)` needs an initializer (Q44).
58. [I14] §6.4 separates top-level compile-time constants and named functions from block-level `const` bindings (floats and `const` without an initializer are not decided).
59. [I15] §6.7 and §8.7: a non-`void` function returns a value on every path.
60. [I16] §6.3 literal form `(params) [-> R] => body`.
61. [I17] Annex B now precedes Annex C; section renumbering is not done, because other files cite the numbers.
62. [I18] §8.4: `default` is required in every `match`, including when every variant is listed.
63. [I19] §9.8: the `where` TBD is removed; run-time generics stay TBD.
64. [I20] §11.2 uses `calloc` only.
65. [I21] §7.2: auto-dereference names borrows and `own`; raw `ptr` stays under `unsafe`.
66. [I22] the Q35 decisions are stated in §4.3, §4.4 and §13.3.
67. [I23] Annex C: `cinclude` item, `~`, optional `const` type, borrow sugar; `x as T` has its own row in §7.1; the annex is stated to cover `cat.sc` only.
68. [S1] Annex B: settled items removed.
69. [S2] Annex A gains Q-P1, Q-P2, Q-P3, G.4.0 to G.4.7, G.5, H, I, Q50 (tagged unions) and Q51 (indexing).
70. [S4] §1.4 states which reserved words have no meaning and which have a use.
71. [S5] §3.2 states that a fuel failure has its own diagnostic; "matches the prototype" removed.
72. [S6] and [T1] "REQ-5" for C99 output is now "design rule 5" in §0.3, §16 and F.1.
73. [T2] §16 row REQ-24 has the requirement's title and section 12.1, 4.2, 4.8; the row is added to `requirements.md` §3.
74. [T3] REQ-18 lists 3.1 to 3.5; REQ-20 adds 4.8 and 9.9.
75. [T4] REQ-21 adds §3.2 and the new §15.3.
76. [T5] REQ-22 adds §9.9.
77. [T6] REQ-7 and REQ-13 rows are the same in both traceability tables.

Round of 2026-12-03, syncing this document to `spec/language.md` after the review fixes:

78. Gate default changed to `tested` (G.4.5, C.6, Still open); the default build accepts `proved` and `tested` and rejects `assumed`.
79. `Copy(T)` now excludes only `own`; `ptr(T)` and `gc(T)` are copyable (G.4, G.4.6).
80. `while` and C-style `for` pass the termination check when `decreases(e)` is verified (C.4, G.4.2, F.1).
81. `default` is required only on non-exhaustive `match`; C.3 states the normaliser rule for an exhaustive `match` with no `default` (C.3, F.1, B.9).
82. Payload bindings exist (language §4.3b); the payload smaller-term rule is still open (C.3, C.4, F.2 #9).
83. `old(x)` is part of the language (E510); B.4 no longer calls it out of scope (B.4).
84. §2.2 step references updated to the 8-step order (D.1, F.2 #11).
85. Q48 and F.2 #16 settled by language §3.5: every syntax-refined parameter is unevaluated (F.2 #16, Still open).
86. Primitive satisfactions are prelude-only; H.8 names the prelude unit (H.8, G.4.0).
87. Status and decision labels updated (A, G.1, C.3, C.4); `v0.x` wording removed (H.3, H.6, I.5).

Round of 2026-12-04, applying the 8 `fix-rules-*` proposals:

88. Ordinary-code `requires` discharge separated into fuel-free two-sided judgment `G |- e ==> b` (§C.3a) with loop-entry invalidation and C.5-purity/mutation rules; run-time `requires` gets level `runtime` ranked with `tested` (B.4, C.3a, D.1, D.3, G.4.5, G.4.6).
89. `rewrite(h, p)` normalises `G` and `a`, replaces capture-avoidingly under binders and in type arguments, checks well-typedness, and elaborates to motive-annotated `rewrite` for `judge`; `rewrite_at` added as library pattern (C.2, D.3).
90. Proof application is unary (`p(h)`) with `p(h1, ..., hn)` sugar, scoped strictly to proposition implication; core file stores unary `app(p, h)` (B.2, C.2, D.3).
91. Aggregate normal forms compare structurally by type and contents (including neutral aggregates), excluding `union` and non-C.5 types, charged to fuel (C.3, C.5).
92. Hypothesis parameters promoted to `spec/language.md` §9.9 and Annex A; right-associative desugaring specified (A, B.2).
93. `Index`/`IndexRef`/`IndexMut`/`IndexSet` selected by syntax and place context, with per-requirement coherence (B.7, Still open, language §7.1).
94. Same-unit rule for laws and proof defs (with `include`d files in-unit and `prelude/laws.sc` as exception); B.8 report fixed to `sort.sc:10` (B.2, B.8, D.3).
95. Method calls are sugar for qualified calls with explicit receiver adjustment; synthetic built-in requirement removed (H.5, H.7, language §6.7).

## Still open

- Whether a `token`-typed argument to a proposition constructor is passed as its value (B.1's recommendation). Language §3.5 and Q48 settle the other half: every syntax-refined parameter is unevaluated.
- Whether a complete `test(all())` enumeration, re-run by `judge`, may count as a proof. That would remove the narrow-width prelude entries from assumption sets. Left as `tested`.
- Facts do not combine: a `default` arm after all 256 `u8` literals is not recognised as unreachable, and (`x == 0`, false) does not give `x > 0`. A small fact-contradiction rule for `absurd` would fix this, at the cost of a larger core.
- Generic proofs inside a requirement (using `Ord`'s laws as hypotheses): the assumption set then depends on each satisfaction's modes, so it is computed per instantiation. How such a proof is written and reported is not specified.
- Who reviews a change to `prelude/laws.sc`, and how the review is recorded, is a project process, not a language rule.
- Q-P1, Q-P2 and Q-P3 are decided (G.0, G.2, G.3) and recorded in `spec/language.md` Annex A. The open conflicts of F.2 are #7, #9, #13 and #14; #15 and #16 are settled.
- Open after the 2026-12-02 round: the name of the pragma that opts a type constructor in to `fn @` calls (G.5); whether a plain enum is stored as an `i32` (the old §6.5) or as its tag (§4.3b); how a tagged-union payload counts as smaller in C.4 (§4.3b); the spelling of a generic function compiled to run-time code (§9.8).
