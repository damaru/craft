# Rules, Laws, and Proofs in Craft

This document specifies rules, laws, contracts, satisfactions, proofs, the checker, dispatch and coherence. Parts A, B, C (including C.3a), D, G, H and I are normative, with the same standing as `spec/borrow-checker.md`: `spec/language.md` §9.9 lists the forms and defers to this document for their rules. Where this document and `spec/language.md` disagree, the more specific rule here governs laws, contracts, satisfactions, proofs and the checker, and `spec/language.md` governs everything else; a disagreement is a defect to fix in both.

Related: `spec/language.md` (§3, §4.2, §4.3b, §4.8, §6.7, §7.1, §8.4, §9.7, §9.8, §9.9, §10, §15.3), `spec/requirements.md` (REQ-21, REQ-22, FR-20.5, FR-22.1 to FR-22.7).

---

## A. Scope and principles

Rules, laws and proofs are written in Craft. There is no separate proof language and no external prover (Z3, Viper, CBMC, Lean). Proofs go through Craft's parser, type checker and interpreter.

- D1. Rules, laws and proofs are written in Craft.
- D2. A compile-time function is defined `comptime fn name(...)` and called `name(...)` (§3.1, §3.5).
- D3. A constraint is not limited to types; it may state a semantic property such as ordering, purity or idempotence (§9.8, FR-22.3).
- D4. A semantic constraint is proved by the checker or assumed by the programmer, and the source says which (§9.8, FR-22.7, design rule 2).
- D5. User-defined checkers, linters, rules and proof or constraint verifiers are compile-time functions; they may read the program but may not change its types, ownership, access or lifetimes (FR-20.5).
- D6. The trusted core is small and auditable, and claimed proofs get a second, independent check, in the spirit of Bend's `--verdict`.
- D7. Compile-time code runs under a fuel budget (§3.2). Floating-point values are outside the compile-time subset.

The normative forms are `requirement`, `satisfy`, `law`, the contract clauses `requires` and `ensures`, the discharge clause `by`, the proposition constructors `eq` and `holds`, the prelude rule (B.9), the proof terms `refl`, `rewrite`, `absurd` and `todo`, the status words (C.6), the ordinary-code `requires` judgment (C.3a), the checker phases (D.1), the report format and failure fields (D.2), and the trust and second-check rules (D.3).

The scope of the minimum is indexing (`directory["John"]`), generic bounds (`where T: Ord`) and laws such as "sort returns a sorted array". User checkers are given an entry point (B.6) and a trust rule.

## B. Language of rules

Five forms. All are Craft items or clauses. None of them is lowered to C, except the run-time check of a `requires` clause (B.4).

| Form | States | Written |
|---|---|---|
| requirement | a named set of operations and laws over type parameters | `requirement Name(T: type, ...) { ... }` |
| theorem | a proposition over its parameters, with a discharge mode (or a body) | `theorem name(params) -> P [by mode] (; | block);` |
| contract | a precondition and postcondition on one function | `fn f(...) -> R requires(e) ensures((r) => e) by mode { ... }` |
| satisfaction | which types meet a requirement, and with which functions | `satisfy Name(Args) { ... }` |
| proof | a value of the proposition's type | `comptime fn name(params) -> P { ... }` |

### B.1 Propositions

A proposition is a compile-time value of the compiler-defined type `prop`. Like `type` and `token` (§3.5), `prop` exists only at compile time. A proposition is built by compile-time functions from the prelude:

| Constructor | Meaning |
|---|---|
| `eq(T, a, b)` | `a` and `b`, both of type `T`, are equal (meaning:) |
| `holds(e)` | `eq(bool, e, true)` |
| `(P, Q) -> R` | if `P` and `Q` hold then `R` holds; this is the function type of §4.6 with propositions as its types |
| `forall(x: T, P(x))` | for every `x: T`, `P(x)` holds; the dependent function type, with the core introduction and elimination rules of C.2; `exists(x: T, P(x))` (G.4.7) is its dual pair |

- **Quantifiers.** `forall(x: T, P(x))` and `exists(x: T, P(x))` have the same binder syntax (a quantifier primary, `spec/grammar.md` §2.9) and are allowed wherever a proposition type is allowed, including the types of hypothesis parameters: `step: forall(k: u32, (motive(k)) -> motive(k + 1))`. The rule of B.2 that a hypothesis type mentions only earlier value parameters still holds (`k` is bound inside the quantifier). `T` must be a C.5-admissible value type (integers, `bool`, `char`, enums, structs, fixed arrays, read-only slices, `str`, shared borrows of these); it may not be `prop`, `type`, a function type or a requirement. The quantifier is first-order: quantification over predicates is only through law parameters (motives, C.5). `forall` is a reserved prelude name next to `exists` (language §1.4, E209).

- The expression arguments of `eq` and `holds` are `token` parameters: they receive the argument's syntax, unevaluated, under. (`expr` parameters are unevaluated too, so either declaration works.) The elaborator then requires each token to be an expression. Inside them, the law's parameters are free variables.
- **Rule.** an argument that already has type `token` (a `quote`, or a `token` parameter) is passed as its value, not as the syntax of the `quote` form. This lets a user define a proposition constructor as a compile-time function returning `prop`, for example `comptime fn sorted(xs: token) -> prop { return holds(quote { is_sorted($xs) }); }`. This is the user-defined constraint kind of FR-22.4.
- The functions and types a proposition may mention are limited by (G.1): pure functions over value types, with no floats.

### B.2 Law

```
theorem name(x: T, y: U) -> P by mode;
```

- The parameters are universally quantified. `P` is a proposition over them.
- `by mode` is required unless the theorem has a body (a body implies `by proof`) or is open: `theorem name(x: T) -> P;` with no body and no mode is an **open** theorem, `by proof` with no def. A `law` line without `by` is an error (the deprecated alias keeps the old rule): the source always states how the claim is discharged (D4). A body together with a mode other than `by proof` is **E515**. `law ... by mode;` remains accepted as a deprecated alias of the theorem line.

| Mode | Meaning | Reported as |
|---|---|---|
| `by proof` | a proof def `comptime fn name` with the same name and the same signature exists in the same unit (file) and checks (part C) | `proved`, or `proved assuming: ...` (C.6) |
| `by proof(other)` | the proof is the def `other` (used in satisfactions and contracts, where one name serves many laws) | as `by proof` |
| `by test(D)` | evaluated over domain `D`; any failure is a counterexample | `tested over D` |
| `by assume("reason")` | not checked; the reason is required | `assumed: reason` |
| `by check(name)` | the user checker `name` decides it (B.6) | `checked by name`, or as `by proof` if it returns a proof that checks |

Domains for `by test`: `all()` (every value of the parameter types, in ascending order with the last parameter varying fastest; an error when there are more than 2^20 values), `lo..hi` (one integer parameter, in ascending order), `sample(n)` (n inputs from the generator below, so every run with the same seed tests the same inputs). FR-22.7 has two modes: a tested law is an assumed law that carries recorded evidence.

**The `sample(n)` generator (normative).** Every conforming checker produces the same inputs for the same law, seed and target:
- *PRNG.* SplitMix64 over 64-bit unsigned state `s`, all arithmetic modulo 2^64: `next()` sets `s = s + 0x9E3779B97F4A7C15`, then `z = s`, `z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9`, `z = (z ^ (z >> 27)) * 0x94D049BB133111EB`, and returns `z ^ (z >> 31)`.
- *Seed.* The build seed is `0x5AFEC0DE5AFEC0DE` unless `--test-seed=N` gives another. Each obligation has its own stream: its initial state is the build seed XOR the 64-bit FNV-1a hash (offset `0xCBF29CE484222325`, prime `0x100000001B3`) of the UTF-8 bytes of its qualified name, which is the declaring file's canonical path, `::`, and the law name (`f.ensures` for a contract). Adding, removing or reordering other laws does not change a law's inputs.
- *Values*, drawn in parameter order and, inside an aggregate, in field, element and payload order:
  - an integer of width w (fixed-width, `usize`, `isize`, `c_*` at the target width): the low w bits of `next()`, read as two's complement for signed types;
  - `bool`: the low bit of `next()`;
  - `char`: `v = next() mod 0x10F800`, plus `0x800` when `v >= 0xD800` (so surrogates are skipped);
  - an enum (plain or with payloads, including `Option` and `Result`): the variant `next() mod k` for k variants, then its payload;
  - a struct, tuple or `[N]T`: each field or element in order;
  - `[]T` and `str(a)`: a length `L = next() mod (Lmax + 1)`, then L elements (bytes for `str`, which need not be UTF-8, §4.4). `Lmax` is 16 unless `--test-max-len=M` gives another;
  - `ref(a, T)`: a generated `T`, borrowed for the evaluation.
  Any other parameter type (pointers, `own`, `gc`, floats, function values) is an error at the law (C.5).
- *Boundary inputs first.* Let B be the largest boundary set over the law's integer parameters, where the boundary set of an unsigned type is `{0, 1, MAX}` and of a signed type `{0, 1, -1, MIN, MAX}`. Inputs 0 to B - 1 give every integer parameter element `(i mod size)` of its boundary set (integers nested in aggregates included) and draw all other values from the stream. The remaining `n - B` inputs are drawn wholly from the stream. Boundary inputs count towards n.
- *Recording.* The report and the core file (D.3) record the seed, `Lmax` and the target widths. A counterexample is reported with its input index, so it can be reproduced. `judge` does not rerun tests (D.3); a separate tool reruns them by applying this definition.

A theorem with `by proof` and no def is **open**. An open theorem (or the deprecated `law` spelling) fails the gate, as in Bend; the report says `open`.

**Unit placement.** A `law` and its proof def are items of one unit (one file, language §2.1). Every function the law's proposition unfolds must be declared in that unit, or be a `pub` function of an imported unit whose checked body that unit's interface exports (every `pub` function that passes C.5 is exported). Unfolding any other function of another unit is an error naming both units. The interface records the hash of each exported body, so a law's status names the exact bodies it relied on, and a change to an imported body invalidates the law's recorded status. `prelude/laws.craft` (B.9) is checked when the prelude unit is built. (Satisfactions follow the placement rule of H.3: the requirement's unit or the unit of the first argument's head type.)

**Hypothesis parameters** (language §9.9). A theorem and its proof def may list, after their value parameters, parameters whose type is a proposition: `theorem name(x: T, h: P) -> Q`. Multiple hypothesis parameters desugar right-associatively: `theorem name(x: T, h1: P1, h2: P2) -> Q` states the same proposition as `theorem name(x: T) -> (P1) -> ((P2) -> Q)`, and the proof def may use either signature. Rules:
- A hypothesis type may mention only the value parameters listed before it (not earlier hypothesis parameters).
- A hypothesis parameter exists only in laws, proof defs and function literals inside proof defs. It is not allowed in runtime functions, ordinary `comptime fn` functions, struct fields or `const` values outside proofs. This keeps the ban on run-time proof values (G.0, item 3): propositions may appear in types, but no run-time data holds a proof value.
- At a call `name(args, p)` (sugar for `name(args)(p)`, C.2), the value arguments are substituted into `P`, the result is normalised under the facts in scope at the call (C.3), and `p` must check against it. The argument is a proof term: it is checked, never evaluated, and erased.
- Inside the body, `h` can be used only by the proof terms of C.2 (`absurd`, `rewrite`, application, or as an argument). It cannot be the scrutinee of a `match` or the condition of an `if`.

### B.3 Requirement (signature list plus laws)

```
requirement PartialOrd(T: type) {
    fn lt(a: ref(T), b: ref(T)) -> bool;
    fn le(a: ref(T), b: ref(T)) -> bool;
}

requirement Ord(T: type) where PartialOrd(T), Eq(T) {
    theorem irreflexive(a: ref(T)) -> holds(!lt(a, a));
    theorem transitive(a: ref(T), b: ref(T), c: ref(T)) -> (holds(lt(a, b)), holds(lt(b, c))) -> holds(lt(a, c));
    theorem le_total(a: ref(T), b: ref(T)) -> eq(bool, le(a, b), !lt(b, a));
    theorem lt_equals(a: ref(T), b: ref(T)) -> eq(bool, equals(a, b), !lt(a, b) && !lt(b, a));
}
```

(These are the prelude declarations of `spec/generics.md` §4; `f32` and `f64` satisfy `PartialOrd` but never `Ord`, because `le_total` is false when an operand is NaN (and `Eq`, the prerequisite added by fails too); `irreflexive` still holds, since `lt(NaN, NaN)` is false. The laws take `ref` parameters and write no `&` in propositions; `lt_equals` ties `equals` to the order.)

- A requirement is a compile-time entity (FR-22.4). Its parameters are compile-time parameters (`T: type`, §9.8).
- **Prerequisites.** A requirement may name other requirements over its parameters in a `where` clause: `requirement Ord(T: type) where PartialOrd(T), Eq(T) {... }`. A satisfaction of `Ord(X)` is legal only when `PartialOrd(X)` and `Eq(X)` are satisfied (otherwise E505 at the satisfaction); the prerequisites' operations are in scope in the requirement's laws and in every body constrained by `Ord(T)`, and `where Ord(T)` implies `where PartialOrd(T)` and `where Eq(T)`. Prerequisites may not form a cycle.
- `fn` lines are signatures with no body. A receiver is written with its mode as a type, `self: ref(T)` or `self: mut(T)` (§9.2). `self: &T` and `self: ^T` are the same types by the borrow type sugar of §4.2.
- **Lifetime elision in requirements.** The elision rules of `spec/borrow-checker.md` §10.6 apply to every operation signature of a requirement: each elided lifetime is a fresh lifetime parameter of that operation, and result elision is unchanged. A satisfaction's bound function must be a lifetime subtype of the requirement's signature, after substitution of the requirement's arguments (amended by): the non-lifetime types must match exactly, and the lifetimes may differ by subsumption (`static` outlives every region; the bound function may accept shorter or independent input lifetimes and return longer lifetimes such as `static`, `spec/borrow-checker.md` §10.6). A bound function less general than the signature is a type mismatch (E300); M4 checks the non-lifetime equality and the `static` direction, and M5 checks the remaining named/elided lifetimes.
- **Operations with their own type parameters.** A requirement operation's signature may declare type parameters of its own, written as leading `type` parameters as in any `fn` (`fn hash(H: type, x: ref(T), h: mut(H)) where Hasher(H);`), and its own `where` clause over them. Each use is monomorphised per argument (the satisfaction's bound function is generic in the same parameters and is checked against the signature with them substituted), and such an operation is not object-safe: `T` and the operation's own parameters are not all receivers (`spec/generics.md` §5).
- `theorem` lines have no `by` clause (the deprecated `law` spelling is accepted too). Each satisfaction gives the mode for its own types.
- A signature may carry contract clauses (B.4). They bind every satisfying function.
- `where T: Ord` (§9.8) is sugar for `where Ord(T)`. A requirement with several parameters is written in full: `where Index(T, K, V)`. A `struct`, `enum` or `union` may carry requirement constraints in the same syntax (`struct Cell(T: type) where Copy(T)`, language §9.8); they are checked at every type expression that names the type, and the implied bounds are those of `spec/generics.md` §1 (the type's own methods, satisfactions whose first argument is the type, and any function or method whose parameter or return types mention it).
- Inside a generic function constrained by `Ord(T)`, the body may use `Ord`'s operations and those of its prerequisite `PartialOrd` (including `<`, `<=`, `>`, `>=`) on values of `T`, and nothing else (FR-22.2, language §9.8).
- **A requirement's law cited at a concrete type.** A law of `R` for `X`, with a satisfaction `R(X)` in scope, is usable as a lemma in a proof: `Eq.reflexive(i32, &a.x)` is the law `reflexive` of `Eq` at `i32`, written like a lemma call with the requirement's parameters first (C.2, `lemma(args)`). The citation records that satisfaction's discharge of the law in the citing law's assumption set (C.6): a `proved` law of the satisfaction adds nothing, a tested, assumed or open one is listed. Without this, a proof could cite `R`'s laws only abstractly, inside a generic law constrained by `where R(T)` (the proof extension recorded under "Still open"). `std/derive` generates its `Eq` proofs from such citations (`spec/lib/derive.md` §5.2).

### B.4 Contract on a function

```
fn f(params) -> R
    requires(e1)
    ensures((r) => e2)
    by mode
{ ... }
```

- `requires(e)` is a `bool` expression over the parameters. `ensures(lit)` takes a function literal (§4.6) whose parameter is the result; no reserved name such as `result` is introduced.
- **Contract purity.** A `requires` or `ensures` expression, and every function it calls (transitively), must be *contract-pure*: it may not use `unsafe` code, foreign functions, allocation, writes through `mut` or to any place outside its own locals, `var` globals, reads of a place with interior mutability (the closed list of language §7.2: `Atomic`, `Mutex`, `RwLock`, `Condvar`, `Cell`, `RefCell`, `Dyn`, `Task`, `Channel`, `Arena`, `Rc`, `Arc`, `Weak`, `ArcWeak`, `Logger`, `Signals`, the target of a `gc`; so `strong_count()` and `upgrade` are impure), `start`/`spawn`, or I/O. It may form shared borrows of the parameters (including `&p` of an `own` parameter) and may use floats. A violation is E513 at the clause, naming the offending definition. Contract-purity is weaker than C.5 (C.5 additionally bars `own`, `gc`, `ptr`, floats and types that need a drop), so a clause can be checked at run time even when it cannot appear in a proof. Because a contract-pure expression has no observable effect, emitting or eliding its run-time check never changes the program's behaviour, except that a check which fails, or which traps while it is evaluated, traps (§14.4).
- **When `requires` is evaluated.** A run-time `requires` check runs after the callee, receiver and arguments are evaluated (language §7.5) and after two-phase loans of the call are activated, and before the body runs. A trap during its evaluation is reported as a failed `requires` of that call. An `ensures` is never checked at run time; it is discharged by its `by` mode.
- `by mode` applies to the `ensures` clauses and is required when there is at least one. The contract is the law `(holds(e1)) -> holds(e2[r := f(params)])`, discharged by that mode.
- A `requires` clause makes an obligation at every call, checked by the ordinary-code judgment `G |- e ==> b` of C.3a (not the full proof normaliser). If `G |- req ==> false` (including closed `false`), the call is rejected at compile time. If `G |- req ==> true`, the call is discharged statically (`proved`) and no run-time check is emitted. Otherwise it is checked at run time, trapping when false (the rule §7.1 uses for division by zero); the report records it as `checked at run time` with gate level `runtime` (G.4.5, G.4.6).
- A postcondition about the new state of a `mut` parameter is written with `old(x)` in `ensures` (G.4.6, language §9.9). `old(x)` appears only in `ensures`, for a `mut` parameter of copyable type.

### B.5 Satisfaction

```
satisfy PartialOrd(i8) {
    const lt = i8_lt;
    const le = i8_le;
}

satisfy Ord(i8) {
    theorem irreflexive by test(all());
    theorem transitive by test(sample(100000));
    theorem le_total by test(all());
    theorem lt_equals by test(all());
}
```

- Each `fn` of the requirement is bound by a `const` line to an existing function, method or anonymous function (§6.3). Its type must be a lifetime subtype of the requirement's signature with the arguments substituted (B.3). The receiver mode is part of the signature (§6.7).
- Each `theorem` (or deprecated `law`) of the requirement needs a `theorem name by mode;` line. A missing line is an error, so a type never meets a law silently. The structural alternative, where a type meets a requirement just by having the right operations, is rejected for the same reason (old survey §6).
- Contract rule (behavioural subtyping): the requirement's `requires` must imply the bound function's `requires`, and the bound function's `ensures` must imply the requirement's. When the two clauses are identical after substitution, the obligation is discharged at once. Otherwise the satisfaction states a mode for it: `requires by mode;` or `ensures by mode;`. Any bound clause beyond these is an error (G.4.1).
- **Generic satisfactions** (language). A satisfaction may have compile-time parameters, written in parentheses after `satisfy`, and an optional `where` clause:

  ```
  satisfy(T: type) PartialEq(Vec(T)) where PartialEq(T) {
      const equals = vec_equals;   // fn vec_equals(T: type, a: ref(Vec(T)), b: ref(Vec(T))) -> bool where PartialEq(T)
  }
  ```

  The parameters (`T: type`, `a: lifetime`, `const n: u64`) are universally quantified over the satisfaction; every one must occur in the argument list, and no other free name may. The body is checked once, with each parameter abstract and only the `where` clause known about it, as a generic function body is (`spec/generics.md` §1, E512). The bound functions may be generic; they are instantiated with the satisfaction's parameters. A `law` line with `by proof` is checked once, parametrically; a `by test(D)` line is run for each instantiation the program uses, and the report lists the instantiations tested. A satisfaction with no parameters is a concrete satisfaction; a satisfaction whose arguments contain no parameter after substitution is concrete too.
- A satisfaction is checked where it is written, not where it is used. Coherence (at most one satisfaction for each requirement and argument list, and no overlapping generic satisfactions) is settled by H.2 and H.3.
- The prelude gives the satisfactions of the primitive types (`Ord(i32)` and so on). Their law lines are prelude entries under B.9.

### B.6 User checkers and proof-producing tactics

`by check(name)` runs a compile-time function `comptime fn name(...) -> verdict` on the obligation. The checker accepts either of two parameter shapes (dispatched by its declared parameter type):
- `comptime fn name(item: decl) -> verdict` — receives the raw syntax declaration (`decl`, token category of §3.5), intended for syntactic linters and whole-declaration checkers.
- `comptime fn name(goal: Goal) -> verdict` — receives the **elaborated goal AST** constructed from the checked proposition and context, intended for untrusted proof-producing tactics and decision procedures (e.g., algebraic or linear-arithmetic solvers in `std/proof`).

The built-in compile-time types for checkers (`G.4.4`, read-only compile-time values) are:
- **`Goal`**: `{ name: str, params: []ParamInfo, hyps: []HypInfo, target: PropAst, decl: decl }`, where `ParamInfo = { name: str, ty: type }`, `HypInfo = { name: str, prop: PropAst }`, and `PropAst` is a read-only algebraic view of the elaborated proposition and pure term tree (`Eq(ty, lhs, rhs)`, `Holds(term)`, `Imp(a, b)`, `Forall(name, ty, body)`, `Exists(name, ty, body)`, plus pure term nodes `Var`, `IntLit`, `BoolLit`, `BinOp`, `UnOp`, `Call`, `Field`, `Index`, `If`, `Match`, and `Opaque(token)` for constructs outside the pure term subset).
- **`verdict`**: `Pass | Fail([]diag) | Proof(token)`.
- **`diag`**: `{ span: Span, message: str }`.

The checker returns one of three things:
1. `Proof(tok)` (a proof body token): the core checks it against the obligation's elaborated proposition (part C) and emits the verified core proof term for `craft --judge`. The law gets the status of a `by proof` law (C.6). A checker that returns proofs (a tactic or decision procedure) is **untrusted**, because its output is checked by the kernel and `judge` with zero TCB growth;
2. `Pass` or `Fail(diags)`: on `Pass` the law is `checked by name`, and that checker is listed as trusted for it; on `Fail` the diagnostics are reported and the law fails;
3. a compile-time error: the law fails.

Linters over whole declarations use the `item: decl` shape, under the built-in domain `lint`. Checkers register by name. FR-20.5 limits a checker to reading the program.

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

- `x[k]` on a type with a satisfaction of `Index` means `get(&x, k)` with the bound `get` when `x` is a `T`, and `get(x, k)` when `x` is already a `ref(T)`; `get` returns `V` by value. §7.1 states indexing in these terms. The prelude gives arrays, slices and hashtables compiler-provided satisfactions, and only the prelude does (G.4.0), so §4.3 and §7.1 keep their meaning.
- After substitution, the `requires` of `dir_get` is the same as the requirement's, so the contract rule (B.5) is discharged at once.
- `directory["John"]` makes the obligation `holds(dir_has(directory, "John"))`. It becomes a run-time check that traps (B.4), which is the behaviour §7.1 states for an absent hashtable key.
- Syntax and place context select the requirement (language §7.1): `x[k]` in value position uses `Index` (here `directory["John"]` copies `u32`); `&x[k]`, `x[k].field`, and `x[k].method()` use `IndexRef.get_ref`; `^x[k]`, `x[k].field = v`, and `x[k].mut_method()` use `IndexMut.get_mut`; `x[k] = e` uses `IndexSet.set` (else `*get_mut(...) = e`). Place context propagates inward, so `x[i][j] = e` never writes into a copy of `x[i]`. A type may satisfy at most one of each requirement for a given `(T, K)`. The other three requirements are declared in language §7.1; `IndexRef` and `IndexMut` carry the same `has` and `requires(has(...))` as `Index`, and `IndexSet.set` has no `requires`. `Directory` here satisfies only `Index`, so a shared-place use of `directory["John"]` reads from a copy (the fallback of §7.1, since `u32` is `Copy`), and `directory["John"] = 5` is E505.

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
sort.ensures       tested over sample(10000) of [8]i32   sort.craft:9
sort_sorted        tested over sample(10000) of [8]i32   sort.craft:10
```

- `is_sorted` is written recursively so that a proof can use induction.
- A permutation clause (`is_perm(xs[0..N], r[0..N])`) belongs in the same `ensures`, and is left out here to keep the example short.
- `is_sorted` passes the termination check of C.4 because the path to `is_sorted(xs[1..])` carries the fact (`xs.len <= 1`, false) from the fall-through rule of C.3, so `xs.len >= 2`.
- To move from `tested` to `proved`, change the mode to `by proof` and write `comptime fn sort_sorted`. If that proof uses a lemma `insert_sorted` that is still `by assume("pending")`, the report says `sort_sorted  proved assuming: insert_sorted (assumed: pending)`, never `proved` (C.6).

### B.9 The prelude: the trusted list of assumptions

**Prelude assumptions.**
- The prelude's laws and the `theorem` lines of its satisfactions are one fixed list in one file, `prelude/laws.craft` (the file name is unchanged; its law lines are written `theorem`). No other file of the prelude, and no compiler table, may state a law. A user program cannot add to the list; it states its own assumptions with `by assume` in its own files.
- Each entry carries its reason: `theorem add_zero_u32(x: u32) -> eq(u32, x + 0, x) by assume("§4.1: wrap-around addition of 0");`. A reason cites the spec section that makes the law true.
- An entry whose domain is at most 2^20 values (one 8-bit or 16-bit parameter, or two 8-bit ones) uses `by test(all())` instead of `by assume`. A law still has one mode: the 8-bit and 16-bit versions are separate entries from the 32-bit and 64-bit ones.
- The prelude is real, parsed Craft (`prelude/ints.craft`, `prelude/laws.craft`, `prelude/c99.craft`), a set of compiler-provided units (language §3.1). Its bodiless builtins (`include`, `error`, `eval`, `box`, `drop`, `swap`,...) are intrinsic declarations (`fn name(...) -> R;`), legal only in these units (E116 elsewhere); the compiler binds each by unit and name, and the declared signature is normative.
- The tool reports the total (`prelude: 41 entries, 29 assumed, 12 tested over all()`), the SHA-256 of the file, and, for each law, the entries it uses (C.6). The core file (D.3) records the same hash, so `judge` checks against the same list.
- Adding, removing or changing an entry is a change to the trusted base. It needs review, and the change log of `prelude/laws.craft` records who reviewed it.

**What the core proves without the prelude.** An integer identity needs no entry when both sides reduce to the same term under the normaliser of C.3, which applies the wrap-around semantics of §4.1 and §7.1. That happens in two cases:
1. both sides are closed: `eq(u8, 255 + 1, 0)` and `eq(i8, -128 - 1, 127)` are proved by `refl()`;
2. both sides reduce to the same neutral term after unfolding and substitution: `eq(u32, add(x, y), x + y)`, where `fn add(a: u32, b: u32) -> u32 { return a + b; }`, is proved by `refl()`.

An identity that needs an algebraic step on a neutral term, such as `x + 0 == x` or `x + y == y + x`, is not proved by the core. It is a prelude entry, or a user lemma that cites one. A case split does not help, even at 8 bits: in an exhaustive `match` with no `default`, an arm is taken only when a fact selects it, and in a `default` arm `x` stays neutral (C.3).

---

## C. Proof language

### C.1 What a proof is

A proof of `P` is a Craft value of type `P` (Bend's model: a proposition is a type, and a proof is a def of that type, with no tactics). A proof of the law `name` is a compile-time function with the same name and the same signature:

```
law name(x: T) -> P by proof;
comptime fn name(x: T) -> P { ... }
```

`theorem name(x: T) -> P { ... }` is the surface form that writes both lines at once: it desugars to that pair.

- Bend keeps claims and proofs in two files (`LAWS.bend` written by a human, `PROOF.bend` written by a tool). In Craft a law and its proof def are in one file, because each file is its own unit (language §2.1) and a proof def must be in its law's unit (B.2); a split into two files is not possible. A `comptime fn name` proof def with no matching `law name` (or `theorem name`) in its unit is an error.
- A proof def is checked, never run, and never lowered. Its name follows §3.1: a law and a runtime function cannot share a name. A law and its proof def are one entity, so they may share theirs.
- A proof def's body uses only the forms of C.2 and `return`. Loops, `var`, assignment and `defer` are errors in a proof def.

### C.2 Proof terms

These are the only terms with proof meaning. Everything else is ordinary Craft, checked by the ordinary type checker.

| Term | Checks against | Rule |
|---|---|---|
| `refl()` | `eq(T, a, b)` | `a` and `b` have the same normal form (C.3) |
| `rewrite(h, p)` | goal `G` | `h: eq(T, a, b)`; normalise `G` and `a`, replace every occurrence of `nf(a)` in `nf(G)` with `nf(b)` (capture-avoiding, descending under binders and into type arguments; no-op if absent), check `G'` is well-typed, and check `p` against `G'`; elaborates to a motive-annotated `rewrite(motive, h, p)` in the core file (D.3) |
| `absurd(h)` | any goal | `h: eq(T, a, b)` where `a` and `b` normalise to different literals or enum variants |
| `(h1, h2) => q` | `(P1, P2) -> Q` | `q` checks against `Q`, with `h1: P1` and `h2: P2` in scope |
| `(x, h) => q` | argument to `exists_elim` (G.4.7) | `q` checks against the target proposition with value `x: T` and hypothesis `h: P(x)` in scope |
| `(x) => q` | `forall(x: T, P(x))` | introduction: `q` checks against `P(x)` with a fresh `x: T` in scope and no facts about it. Whether a binder is a value binder or a hypothesis binder is decided by the expected goal; a mixed `(x, h) => q` against `forall(x: T, (P(x)) -> Q(x))` is the curried form `(x) => (h) => q` |
| `p(v)` | `P(v)` | elimination: `p: forall(x: T, P(x))` and `v` a value term of type `T`; the result is `P(v)` by capture-avoiding substitution. `p(a1,..., an)` is currying sugar, so `step(k, ih)` is `step(k)(ih)` |
| `p(h)` | `Q` | unary proof application: `p: (P) -> Q` and `h: P`. Scoped strictly to proposition implication (runtime function types in §4.6 are uncurried). `p(h1, ..., hn)` is sugar for `p(h1)...(hn)`, matching `(P1, P2) -> Q` as `(P1) -> ((P2) -> Q)`. A partial proof application may be bound with `const` inside a proof def |
| `lemma(args)` | the lemma's proposition, with `args` substituted | the call of another law, including a requirement's law at a concrete type (B.3); the dependency is recorded (C.6) |
| `name(smaller)` inside `comptime fn name` | the same, with `smaller` substituted | the induction hypothesis (C.4) |
| `const h: P = e;` | (a statement) | `e` checks against `P`; `h` is then in scope |
| `match x { ... }`, `if c { ... } else { ... }` | goal `G` | case refinement (C.3) |
| `todo()` | any goal | prints the goal, the hypotheses and the facts in scope (FR-21.7); the law is **open** |

- Both sides of `h` in `rewrite` and `absurd`, and the goal, are normalised under the same facts before they are compared.
- A proof splits cases with `if`, not `when`. `when` (§3.1) keeps one branch of a condition known at compile time; a proof's condition is usually a neutral term, and both branches must be checked. `when` in a proof def keeps its §3.1 meaning and is an error when its condition is not closed.

`sym`, `trans`, `cong` and `rewrite_at(motive, h, p)` (for rewriting selected occurrences; provable from surface `rewrite` because `motive` is an opaque parameter) are library lemmas proved from these terms (I.1). They are not part of the core.

**Binder form.** `(x, h) => q`, a function literal with a proof binder, is the proof term form used by `exists_elim` (G.4.7), and `(x) => q` is the introduction form of `forall` (above). They are proof terms only, not run-time closures. The `forall` rules are **core rules**, not prelude assumptions: a law that uses `forall` is plain `proved`, unlike one that uses `exists` (G.4.7), and the second checker `judge` implements Π introduction and elimination (D.3).

### C.3 Equality

`refl()` is accepted when both sides reduce to the same normal form. The interpreter computes the normal form:
- A closed term is evaluated as compile-time code is evaluated (§3.2), with the integer semantics of §4.1 and §7.1 (wrap-around at the type's width; traps). For `usize`, `isize` and the `c_*` types the width is the build target's (language): a proof whose checking depends on that width holds for the target it was checked for, and the core file (D.3) records the target widths so `judge` uses the same ones.
- A free variable is a neutral term. A primitive operation on a neutral term stays as written: `x + 0` is not reduced to `x`.
- A call is unfolded when its body, evaluated with the facts in scope, reaches a `return` without getting stuck at a `match` or `if` on a neutral term; the call is replaced by the returned term. Otherwise the call stays as written, as a neutral term. This keeps `count_down(n - 1)` in the form in which the induction hypothesis states it. A range `for` (section 8.5) is unfolded as recursion over its range (G.4.2).
- A `while` loop, and a C-style `for` (first desugared to `init; while cond { body; step }`, with `continue` jumping to `step`), is unfolded as a recursive helper whose state is the tuple of locals the loop assigns. Each iteration evaluates `cond` under the facts in scope: a closed `true` runs the body (which may end the iteration early by `continue`, or leave the loop by `break`), a closed `false` leaves the loop, and a neutral condition makes the loop, and so the enclosing call, stuck (the call stays neutral, as for a stuck `match`). Unfolding uses fuel like any evaluation; whether the loop counts as terminating is decided by C.4, not by unfolding. An iterator `for` writes through `mut` (`next(^it)`, language), so C.5 already keeps it out of functions a proof unfolds.
- A term that traps or runs out of fuel has no normal form. This includes a call of `trap(msg)`, `unreachable()` (language §13.1) or a function declared `diverges` (language §6.3) reached by the normaliser; a `diverges` function is not C.5-pure and may not appear in a proposition or proof (E503). `refl()` then fails with "no normal form"; it never succeeds.
- A shared borrow of value data (`ref(T)` parameters of laws such as `reflexive(a: ref(T))`, language) normalises transparently: `equals(a, b)` on borrowed arguments has the normal form of the operation applied to the pointed-to values, and no `&` is written in propositions (C.5 admits shared borrows of value data).
- **`forall`.** Two `forall` types are equal when their domains are equal (G.5.2) and their bodies have equal normal forms up to renaming of the bound variable; `rewrite` already descends under binders (C.2). An application `p(v)` of a `forall` proof reduces by substitution of `v` for the bound variable.
- **`sizeof` and `alignof` (language §7.1).** The forms are pure. In a proof term or a proposition, `sizeof(T)` and `alignof(T)` of a concrete `T` evaluate to the literal given by the layout model of `std/target`, which the core file records with the target widths (D.3); of an abstract `T` they are E609.
- Normal forms are compared structurally, up to renaming of bound variables: by type, then recursively by normal form of each element/field in declaration or iteration order, never by pointer identity (arrays by elements in order, length is part of the type; structs by fields in declaration order; enums by tag then payload; slices and `str` by length then elements/bytes). Neutral aggregates (e.g. `[x, 1, 2]` of type `[3]i32` for free `x`) compare structurally as well. `union` and any aggregate containing a non-C.5 type (`own`, `gc`, `ptr`, `f32`, `f64`, `union`) are excluded from `eq`. Aggregate comparison charges fuel per element/field compared.

**Case refinement.** A *fact* is a pair (`bool` term, value). The facts in scope apply to the goal, to the hypotheses, and to every function body the normaliser unfolds while checking that part of the proof.
- `match x { c1 => B1 ... ck => Bk }`, with an optional `default => D` arm, where `x` is a value parameter (as in Bend, the scrutinee is a variable; payload bindings are those of language §4.3b):
  - in arm `ci`, `x := ci` is substituted in the goal, the hypotheses and the facts, and `Bi` is checked;
  - in the `default` arm, nothing is substituted. The arm adds exactly the facts (`x == c1`, false), ..., (`x == ck`, false), one for each literal or variant listed in *this* `match`, and nothing else. In particular, `default` after listing every variant but one does not fix `x` to the remaining variant.
  - an exhaustive `match` (language §8.4) has no `default`; each listed pattern's arm is checked with its substitution, as above.
- `if c { T } else { E }`: `T` is checked with the fact (`c`, true), and `E` with (`c`, false). `c` may be any `bool` expression.
- Fall-through: after `if c { T }` with no `else`, where every path through `T` leaves the block (it ends in `return`, in a call of a function declared `diverges` or of `trap`, `unreachable` or `longjmp` (language §8.2), or in `break` or `continue` of an enclosing loop), the rest of the block has the fact (`c`, false). (`is_sorted` in B.8 relies on this; `assert(i < n)` expands to `if !(i < n) { trap(msg) }` and so discharges `requires(i < n)`.) The same rule applies to a `match` arm only where this section has an arm-wise equivalent; it has none today, so nothing changes for `match`.
- The normaliser uses facts in three places. A term whose normal form equals a fact's term, up to renaming, reduces to the fact's value. Given (`x == c`, false), `x != c` reduces to `true`. A `match` on a neutral `x` takes the arm whose pattern is `c` when there is a fact (`x == c`, true); it takes its `default` arm when the `match` has one and there is a fact (`x == c`, false) for every pattern `c` that this `match` lists; otherwise it is stuck. An exhaustive `match` with no `default` is stuck unless a fact selects one of its arms.
- No other reasoning is done with facts. In particular, (`x == 0`, false) does not reduce `x > 0` on a `u32`.

**Integer identities** are covered by B.9: the core proves one only when both sides reduce to the same term under wrap-around. All others are prelude entries. The core has no arithmetic rules (G.2).

### C.3a Static `requires` discharge in ordinary code

Proof defs use the full normaliser of C.3. Ordinary (non-proof) functions share the same `(term, bool)` fact model but use a small, fuel-free, two-sided structural judgment `G |- e ==> b` (`b in {true, false}`) to discharge call-site `requires`:
- `(fact)`: if `(e, b)` is in `G`, then `G |- e ==> b`.
- `(not)`, `(and)`, `(or)`, `(eq-bool)`: standard truth-table rules; given `(x == c, false)`, `x != c ==> true`.
- `(closed)`: a closed `e` with no user calls is evaluated once under §4.1/§7.1 semantics; if it traps, the judgment does not hold.
- No unfolding of calls with free variables, no prelude laws (B.9), and no arithmetic identities (G.2). A syntactic call term (e.g. `if is_positive(n) { f(n) }`) is discharged by `(fact)` when `is_positive` is C.5-pure.

**Fact grammar and invalidation (ordinary code):**
- A fact term may contain no dereference, no index, and no `mut`/`^` argument; it may mention only `const` bindings, value parameters, `var` locals, and field reads of `ref` bindings (never `mut` parameters, `own`/`gc`/`ptr` bindings, or `var` globals). It may not read a place whose type has interior mutability (the closed list of B.4 and language §7.2: `Atomic`, `Mutex`, `RwLock`, `Condvar`, `Cell`, `RefCell`, `Dyn`, `Task`, `Channel`, `Arena`, `Rc`, `Arc`, `Weak`, `ArcWeak`, `Logger`, `Signals`, or the target of a `gc`). Every function call in a fact term must be C.5-pure.
- **Roots.** The *roots* of a fact are the local variables and parameters its term reads, including the root of each field path (`r` for `r.f`). Invalidation is per root.
- **Invalidation is driven by the borrow checker's loans, not by the syntax of the write**. Every fact with root `v` is dropped from `G` at each of these points:
  1. an assignment to `v` or to any place rooted at `v`;
 2. the creation of any `Mut` loan whose place overlaps `v` (borrow-checker.md §10.4): an explicit `^v` or `^v.f`, a deref-borrow `^p` of an owner rooted at `v`, the receiver adjustment of a `self: mut(T)` method call (§6.7), the `^v` an indexing desugaring passes to `get_mut` or `set` (§7.1), the implicit reborrow of an exclusive view rooted at `v` passed as a call argument, `for x in ^v`, `match ^v`, a `mut` capture of `v` by a closure (§9.5), and a `mut(s,...)` capture of `v` by a `start` or `spawn` task (`spec/concurrency.md` §3). A two-phase loan (language §7.5) counts as created at its activation, after the call's own `requires` has been judged: while reserved it permits no direct write (an inner call may borrow the place and complete before the outer activation);
  3. any conversion of a borrow of a place rooted at `v` to a raw pointer (`raw_ptr`, `as ptr(T)`, §12.3). After that point `v` is *exposed*: no fact with root `v` is formed for the rest of the function.
- Rule 2 is complete because of the borrow rules. A fact on `v` is formed only by reading `v`, and reading `v` while a `Mut` loan overlapping `v` is live is E001 (§10.4). So when the fact is formed, no earlier exclusive borrow of `v` can still be used, and any later write to `v` needs either a direct assignment (rule 1) or a new `Mut` loan (rule 2). Writes through a borrow variable (`m = ^v; *m = 0;`), through a mutating closure, through a task, or through `swap(m, ...)` all fall under rule 2 at the point where the loan was created.
- Any condition containing an impure call or a `mut`/`^` argument forms no fact. The `Mut` loans it creates invalidate their roots by rule 2 before the branch or loop body is entered.
- Entering `unsafe` clears `G` and forms no facts inside the block. Facts formed after the block follow the rules above.
- **Loops:** before checking a loop body (and before a C-`for` step), drop from `G` every fact whose root is assigned, or on which a `Mut` loan is created, anywhere in the body or step (loop-entry invalidation, using rules 1 to 3 over the whole body). For `while e` and C-`for (init; e; step)`, add `(e, true)` inside the body (if well-formed) and `(e, false)` after the loop unless the body contains a `break` exiting that loop. Range `for`, element `for`, iterator `for` (language), and `decreases(e)` add no fact; the iterator variable of an iterator `for` is a fresh root.
- **`match`:** in ordinary code, do not substitute `x := ci`; add `(x == ci, true)` to `G`, so a later assignment to `x` or `Mut` loan on `x` drops it by rules 1 and 2.
- Because C.3a decides whether a run-time check is emitted, an error in these rules removes a safety check. D.3 lists C.3a in the trusted base until discharge certificates are checked.
- **Discharge certificates**. For every call whose `requires` C.3a discharges statically (`proved`, no run-time check emitted), the compiler records a *discharge certificate* in the core file, next to the function's borrow certificate (borrow-checker.md §10.12) and keyed to its CFG points. It holds: the call site and CFG point; the `requires` term with the arguments substituted; the derivation of `G |- req ==> true` as a tree of the rules above (`fact`, `not`, `and`, `or`, `eq-bool`, `closed`); for each `(fact)` leaf, the fact's term, its value, its origin (an `if` or `while` condition and the edge taken, a C-`for` condition, a fall-through `if` whose body leaves the block by `return`, a diverging call, `break` or `continue` (C.3), or a `match` arm) and the CFG point where it was formed; and the roots of every leaf. A call whose `requires` was judged `false` is a compile error and a call checked at run time needs nothing, so neither gets a certificate.
- **Current scope.** In this version `judge` re-checks the derivation of each discharge certificate and the origin rule of each fact, and does not walk CFG paths: a certificate carries no CFG and no loan events, and the discharge itself is reported as `main checker only`. The path walk below is adopted with the borrow certificates of G.4.3.
- `judge` re-checks each discharge certificate: it re-derives the judgment from the tree, checks that each fact's origin produces that fact on the stated edge, and walks every CFG path in the borrow certificate from the fact's formation point to the call. On each path it checks, from the certificate's assignments, its loan events (phase 6 of borrow-checker.md §10.12) and its `unsafe` region marks, that no rule above (assignment, `Mut` loan creation, raw-pointer exposure, entering `unsafe`, loop-entry invalidation) drops the fact. Any failure rejects the certificate, and `judge` reports the call as `requires discharge not confirmed`; the build then fails under `--judge` with E509, exactly as for a rejected law.

### C.4 Induction and termination

The recursive call of a proof def is the induction hypothesis. Every recursive call must pass a structural check, because a proof that does not terminate proves anything (Bend's `def loop() -> {0 == 1 : U32}: loop()`):
- the arguments are read from left to right: each is passed unchanged until one is smaller, and the ones after it are free (Bend's rule);
- *smaller* is one of: `n - 1` for an unsigned `n` under the fact (`n == 0`, false); `n - 1` for a signed `n` under the fact (`n <= 0`, false) (the measure is `n` itself, bounded below by 0 on that path); `s[k..]` for a literal `k >= 1` under a fact that gives `s.len >= k`, namely (`s.len == 0`, false) when `k = 1`, or (`s.len <= c`, false) with `c >= k - 1`; and a payload variable `v` bound in a `match x { Tag(v) => ... }` arm on `x` (§4.3b), which counts as strictly smaller than `x`;
- hypothesis arguments are not compared; they follow the value arguments;
- a cycle of proof defs through lemma calls, including mutual recursion, is an error.

The same check applies to every function that a proposition calls, with the facts of its own `match` and `if` statements.

**Mutual recursion among unfolded functions.** The check runs on the strongly connected components (SCCs) of the call graph of the run-time functions a proposition unfolds, not on single functions:
- An SCC of one function with no call to itself is not recursive and passes.
- For a recursive SCC `{f1, ..., fk}`, the checker needs a *common measure*: for each member `fi` a parameter position `pi` whose types all agree in kind (all unsigned integers, all signed integers, all slices or `str`, or all values of one enum type). Every call from a member `fi` to a member `fj` in the SCC must pass `fj`, at `pj`, an argument that is either *smaller* (as above, under the facts on the path to the call) than `fi`'s parameter at `pi`, or that parameter passed unchanged; and every cycle of calls in the SCC must contain at least one smaller step. Several common measures may be tried left to right, as in Bend's rule; the first that works is used and named in the report.
- When no common measure works, the whole SCC fails as one unit. Every law that unfolds any member records the single assumption `termination of {f1, ..., fk}` (members listed in name order), instead of one assumption per function.
- A loop inside a member is checked as before (range and element `for` pass; `while`, C-style `for` and iterator `for` need `decreases(e)`). A failing loop makes only its own function fail; the SCC rule is about calls.
- `judge` builds the call graph and SCCs from the core file itself and repeats this check (D.3); a measure chosen by the main checker is recorded in the core file as a hint only.
- Proof defs are unchanged: a cycle of proof defs through lemma calls, including mutual recursion, is still an error (above).

A range `for` and an element `for` over an array, slice or `str` (§8.5) pass. A `while`, C-style `for` or iterator `for` (language) passes when it carries a `decreases(e)` measure that is a non-negative integer and strictly decreases on every iteration (language §8.5, §9.7); without one it does not pass.

**Verifying a `decreases(e)` measure.** The measure is checked, never trusted, by the same structural means as the rest of C.4 (no arithmetic rules, G.2). `e` must have an unsigned integer type (`u8` to `u64`, `usize`, or an unsigned `c_*` type), so it is non-negative by type. On every path from the start of an iteration to the back edge (including paths that end in `continue`, and, for a C-style `for`, the `step`), the facts are those of C.3a for the loop body plus (`cond`, true), and the path must make the measure smaller in one of these recognised ways, with no other assignment to the variables involved on that path:
  1. `e` is a local `v`, and the path assigns `v = v - 1` once, under the fact (`v == 0`, false);
  2. `e` is `n - i` with locals or parameters `n` and `i`, `n` is not assigned anywhere in the loop, and the path assigns `i = i + 1` once, under the fact (`i < n`, true) (normally the loop condition);
  3. `e` is a local `v`, and the path assigns `v = v / k` once, for an integer literal `k >= 2`, under the fact (`v == 0`, false).
A path that leaves the loop (`break`, `return`) needs no decrease. A measure outside these patterns is not verified: the loop is treated as having none, its function records `termination of f`, and the report says `decreases not verified` with the path that failed. Other patterns are expressed by rewriting the loop as recursion (C.4) or are assumed. `judge` re-verifies each measure with its own copy of these rules (D.3). A function that fails the check may still appear in a proposition, but the status of every law that unfolds it records `termination of f` as an assumption (C.6; D4, rule 2). §9.7 is unchanged for all other code.

Example (complete):

```
fn count_down(n: u32) -> u32 {
    match n {
        0 => { return 0; }
        default => { return count_down(n - 1); }
    }
}

law count_down_zero(n: u32) -> eq(u32, count_down(n), 0) by proof;

comptime fn count_down_zero(n: u32) -> eq(u32, count_down(n), 0) {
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

comptime fn sorted_short(xs: []i32, h: holds(xs.len <= 1)) -> holds(is_sorted(xs)) {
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

comptime fn count_down_plus_one(n: u32) -> eq(u32, count_down(n) + 1, 1) {
    return rewrite(count_down_zero(n), refl());
}
```

- `count_down_zero(n)` is a lemma call of type `eq(u32, count_down(n), 0)`. It is not a recursive call, so C.4's size check does not apply to it.
- With no facts, the goal's normal form contains `count_down(n)`, the normal form of the lemma's left side. It is replaced by `0`, giving `eq(u32, 0 + 1, 1)`. The closed sum reduces to `1`, so `refl()` checks.
- The only dependency is `count_down_zero`, which is `proved`, so this law is `proved` too.

### C.5 What a proof may not depend on

A proof, and every function its proposition unfolds, may not use: `unsafe` code, foreign functions (§13.3), `ptr`, `own` or `gc` values, values of a type that needs a drop (`Drop`, language §9.8), `union` values, allocation, writes through `mut`, `var` globals, or floating-point values. (Because writes through `mut` are barred, any slice value in a proof is read-only by construction.) A violation is an error at the proof, and it names the offending definition (Bend: a def that relies on `@unsafe` or foreign code is reported by name). An `ensures` that uses `old(x)` on a function that writes through `mut` cannot be proved with `by proof`; it is `test`, `assume` or `check` (G.4.6).

`sizeof(T)` and `alignof(T)` (language §7.1) are pure and admissible: they involve no `unsafe` code and no value of a banned kind; their value at a concrete `T` comes from the `std/target` layout model (C.3).

**Function-valued parameters.** A law or a proof def may take parameters of function type: capture-free function values, or `comptime fn` functions returning `prop`. Their parameter types and result type must be C.5 value types or `prop`; a parameter of higher-order function type is an error. An *abstract* function parameter (a motive such as `motive: (u32) -> prop`, or a function `f` in `cong(f, h)`) is a neutral term: an application of it does not reduce. A *concrete* function passed for it is subject to this section like any function a proposition unfolds: it must be pure, terminating (C.4) and free of the forbidden dependencies, if it is unfolded. A law that has a function-valued parameter is discharged only `by proof`, `by assume` or `by check`: `by test` is an error (E500), because the `sample(n)` generator of B.2 produces values of each parameter type from the per-type rules listed there, and none of them produces a function value. This legitimises `cong` and `rewrite_at(motive, h, p)` (C.2).

### C.6 Status and dependencies

Each law's report line names three things: its discharge mode (B.2), its status, and its *assumption set*. The assumption set is the transitive closure, through lemma calls and through the laws of the satisfactions a proof uses (a law of `R` cited at a concrete type, B.3, counts as using the satisfaction `R(X)`; conjunction lemmas such as `and_intro` of `std/induct` are `proved` and add nothing), of:
- laws that are `tested`, `assumed`, `checked by` a user checker, or `open`;
- `termination of f`, for each function the law unfolds that fails C.4, or `termination of {f1, ..., fk}` for a mutually recursive group that fails it as one SCC (C.4);
- prelude entries (B.9), named one by one, whether `assumed` or `tested over all()`.

Status words:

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

The checker runs after the unsafe-boundary check and before lowering (step 7 of §2.2). Type inference (`spec/type-inference.md`) and requirement/satisfaction signatures are resolved earlier, in step 4, because the meaning of `x[k]` and borrow checking (step 5) depend on concrete types.

1. **Parse.** The ordinary parser reads `theorem` (and the deprecated alias `law`), `requirement`, `satisfy`, the contract clauses and `by`; a `theorem` desugars to its canonical `law` line and, with a body, its `comptime fn` proof def before this phase.
2. **Elaborate the proposition.** Run the proposition's compile-time constructors (§3.2) to get a `prop` value. Resolve names. Type-check each side of each `eq` at `T`. Check the limits and C.5. Record the functions the proposition calls, and run the termination check on them.
3. **Check the proof term.** A bidirectional check of the `comptime fn` body against the proposition. It uses the normaliser (C.3) for every comparison, the rules of C.2 and C.4, and fuel. It records every lemma, hypothesis and axiom it uses.
4. **Run tests.** For `by test(D)`: evaluate the proposition over `D` with the same evaluator. The first failure is a counterexample.
5. **Discharge ordinary `requires` and record modes.** Run the C.3a fact computation and call-site `requires` discharge for ordinary functions. This phase needs the borrow checker's output: it reads the Mut-loan, two-phase activation and raw-pointer events that `spec/borrow-checker.md` §10.12 phase 6 records per CFG point, so it always runs after borrow checking (step 5 of §2.2) and never before. Store each obligation's mode, domain and dependency set, and print the report. With `--emit-core`, write the core file for the second check (D.3).

Each law, contract, satisfaction law and call-site `requires` becomes one obligation, next to the borrow obligations (§10). Borrow obligations are discharged by the built-in rules of `spec/borrow-checker.md`, and the report says `checked by borrow rules (§10)`. Each function's borrow obligations also come with a certificate that `judge` re-checks (G.4.3).

### D.2 Inputs, outputs, failure report

**Inputs:** the expanded, type-checked and borrow-checked program (not the raw AST); the prelude axioms; the fuel budget; the test limits and seed; the flags `--emit-core` and `--judge`.

**Outputs:** one record per obligation (text, plus the structured form of FR-21.4), containing the name, origin (law, contract, satisfaction, call), span, status, domain and dependencies; the core file, on request; the exit status (0: every obligation meets the gate level of G.4.5; 1: some fail, are open, or are below the gate level; 2: input errors), as in `obcheck_run`.

**Failure report**, with the fields of FR-21.3:

A mismatch, from a proof of `count_down_plus_one` (C.4) written as `return refl();`:

```
error[E500]: proof of law count_down_plus_one does not check
  law:        count_down_plus_one                  laws.craft:3
  step:       count_down_plus_one > return refl()
  span:       proof.craft:12:12
  expected:   eq(u32, count_down(n) + 1, 1)
  observed:   refl() needs equal normal forms; left is count_down(n) + 1 (stuck at match n), right is 1
  facts:      none
  hypotheses: none
  fix:        rewrite with count_down_zero(n) (C.2)
```

A termination failure, from `default => { return count_down_zero(n); }`, gives the call instead of `expected` and `observed`, because the types agree there:

```
error[E504]: recursive call in proof of count_down_zero is not smaller
  step:       count_down_zero > match n > default > return
  span:       proof.craft:7:29
  call:       count_down_zero(n)   argument 1: n, not smaller than n
  facts:      (n == 0, false)
  note:       n - 1 would be smaller under this fact (C.4)
```

A test failure gives the counterexample in place of `step`, `expected` and `observed`. Codes are taken from the E500 to E599 range of §15.2. A failure from running out of fuel names the function and the steps used (§3.2).

### D.3 What is trusted, and the second check

**Trusted when only the main checker runs:** the parser, the elaborator, the interpreter (normaliser) and the proof checker of D.1; the borrow rules; the ordinary-code `requires` judgment of C.3a (target: under 100 lines of C99). Before discharge certificates are checked, `judge` does not re-check C.3a, and the `--judge` output says `requires discharges: main checker only` with their count; once they are checked, `judge` re-checks every static discharge through its discharge certificate (C.3a), C.3a leaves the trusted base, and the output gives the number of discharges confirmed; the user checkers named in `checked by` results. The prelude entries (B.9) and every other assumption are not trusted silently: they appear in the assumption set of each law that uses them (C.6).

**Second check (`craft --judge`).** A separate program, `judge`, reads only the core file. The core file holds, for each law: the elaborated proposition; the fully explicit proof term (every `refl` annotated with its equation, every `rewrite` with its motive lowered from surface `rewrite`, every proof application desugared to unary `app(p, h)`, every `match` and `if` with its facts); the bodies of the functions the proposition unfolds (complete by construction because B.2 requires every unfolded function to be in the law's unit or exported with its body by an imported unit's interface), in a small first-order core (integers of a stated width, `bool`, enum variants, fixed arrays and slices as values, `if`, `match` on literals, local `var` bindings and assignment to locals, `while` loops each carrying its `decreases` measure (a C-style `for` is desugared to `while` in the core), `break` and `continue` of an enclosing loop, range `for`, calls; no `mut` parameters, borrows of locals, heap or globals, which C.5 already excludes); the law's assumption set; the hash of `prelude/laws.craft` (B.9); the Π introduction and elimination of `forall` (C.2), which are core rules `judge` implements itself; and, for the file as a whole, the test seed, `Lmax` and the target integer widths used by `by test` (B.2), so a separate tool can rerun the tests. `judge` has its own reader, its own evaluator (§4.1 and §7.1 semantics written again, independently), its own conversion check and its own termination check (including the C.4 call-graph components and the `decreases` patterns), and it recomputes each assumption set. A function that a `by proof` law unfolds and that uses a form outside the core is a C.5 error at the law, so every unfolded body is in the core. It shares no source code with the compiler. Target size: under 2000 lines of C99.
- It prints `ALL PROOFS CHECK` when every `by proof` law is accepted by both checkers and both compute the same assumption sets, and every borrow certificate and every discharge certificate is accepted. The line after it gives the number of laws that are `proved assuming`, and the union of their assumptions. `ALL PROOFS CHECK` says that the proofs check, not that nothing was assumed.
- Otherwise it prints `SOME PROOFS FAIL` and names each law that fails or is open.
- With `--judge`, a law is reported `proved` or `proved assuming` only when both checkers accept it. Without it, the status carries `(main checker only)` (C.6).

**Known gap, stated as Bend states its own:** the translation from Craft to the core file is not checked. A wrong translation can prove a different statement. The core file is plain text, and the report prints each law's core statement, so a reader can confirm that it says what the law says. Because the two evaluators are independent, a difference in integer semantics between them shows up as a disagreement.

---

## G.0 Dependent types

Propositions may mention values in types. Consequences, which the rest of this document follows:

1. **Traits are a small delta over the rule engine.** A requirement such as `Ord(T)` is a proposition with a type parameter. A satisfaction `satisfy Ord(i8)` is a proof of that proposition. The separate requirement and satisfaction forms of B.3 and B.5 reduce to propositions and their proofs.
2. **Dispatch and coherence stay outside the proof.** A proof says an implementation exists; it does not say which one a call uses, and it does not forbid two. Two rules are needed on top of the proposition checker: a dispatch rule that selects the implementation at a call, and a coherence rule (rules H.2, H.3) that rejects a second satisfaction for the same type and requirement. These are not propositions.
3. **Erasure is a separate concern.** Propositions and proofs are erased before lowering. Anything that needs an operation as a run-time value (a trait object, a monomorphised generic that stores a function) must receive it as an ordinary argument, not through a proof.
4. **The trusted core grows.** The normaliser reduces terms that appear inside types and decides equality of type-level terms. The core has no arithmetic rules; type-level equality is specified in G.5.

What this does not change: C.3 (definitional equality, with the fact model for `match` defaults), C.4 (induction over recursive proof defs), B.9 (the prelude as the list of trusted assumptions), and D.3 (the second check).

## G.1 Propositions

Parameters are universally quantified, written as the law's parameters. Propositions are built from `eq`, `holds` and implication. They may call pure functions over integers, `bool`, enums, structs, fixed arrays and read-only slices. No floats, no pointers, no propositions stored in data. Existentials are provided by the prelude pair `exists(x: T, P(x))` (G.4.7).

## G.2 Equality

Equality is definitional. `refl()` is accepted when both sides have the same normal form under the interpreter (C.3). `eq` is a proposition whose only proof is `refl`, and `rewrite` uses it.

Identities on neutral integers (`x + 0 == x`) are not definitional. They are prelude entries (B.9): `by test(all())` at narrow widths, `by assume` otherwise, one mode per entry, listed in the assumption set of every law that uses them. A decision procedure can be added outside the core as a user checker that returns proof terms (B.6).

## G.3 Induction

Induction principles are library functions, and each is proved with the recursive proof defs of C.4. A motive may be a proposition-valued function. For example, `comptime fn induct_u32(motive, n, base, step) -> motive(n)` (the library signature is `spec/lib/induct.md`). The step hypothesis is `step: forall(k: u32, (motive(k)) -> motive(k + 1))`, and the value parameters `motive, n` come before the hypotheses `base, step` (B.2); the law is discharged `by proof` (C.5, function-valued parameters). A recursive proof def uses its recursive call as the induction hypothesis under the structural check of C.4.

## G.4 Requirements and definitions

**G.4.0 Coherence and visibility of satisfactions** (rules H.2, H.3). A satisfaction is visible wherever both its requirement and its first argument's type are visible. Prelude requirements are satisfied for primitive types only in the prelude; a user requirement may be satisfied for primitive types in the unit that declares the requirement. Foreign (C) types need a struct wrapper in Craft before they can be satisfied. The placement rule is the orphan rule of H.3.

**Copy(T).** `Copy` is a prelude requirement with no operations. The compiler satisfies it for exactly the types listed in language §9.8: primitives, `ptr(T)`, `gc(T)`, shared views (`ref(a, T)`, `[]T`, `str(a)`, `dyn_ref`), capture-free function values, shared and GC closures, and arrays, tuples, structs and enums whose parts are all copyable; `own`, exclusive views (`mut`, `slice_mut`, `dyn_mut`), mutating and owned closures, `dyn_own`, and any type that needs a drop (`Drop`, language §9.8) are not copyable. User code may not write `satisfy Copy`, so the prelude is the only satisfier (H.2, H.3). The same definition serves E512 on copying an abstract `T` (language §9.8), `old(x)` (G.4.6) and match payloads.

**Drop(T).** `Drop` is a prelude requirement with one operation, `fn drop(self: mut(T))`, and no laws. Unlike `Copy`, user code satisfies it, only in the unit that declares the type (H.3) and under coherence (H.2). Its operation is called only by the compiler's drop elaboration (borrow-checker.md §10.3), never by name. A type that needs a drop is not `Copy` and is outside proofs (C.5).

**Send(T) and Sync(T).** Structural prelude requirements with no operations, satisfied by the compiler per the table of `spec/concurrency.md` §3; `Copy` implies neither. `Send` and `Sync` (and `Drop`, for `pragma(may_dangle(P))`, `spec/borrow-checker.md` §10.4) are the requirements a satisfaction may mark `unsafe`: `unsafe satisfy Send(T) { }` and `unsafe satisfy Sync(T) { }`, written in the unit that declares `T` (H.3), assert thread safety that rests on `unsafe` code and are not checked; `pragma(may_dangle(P)) unsafe satisfy (...) Drop(C(...))` asserts that `drop` does not inspect `P` (`spec/generics.md` §4). An `unsafe satisfy` is listed in the proof report like an assumption, and any other requirement written with `unsafe satisfy` is an error.

**Zeroable(T).** A second compiler-satisfied prelude requirement with no operations, under the same rules as `Copy`: user code may not write `satisfy Zeroable`. It holds for the types whose all-zero bit pattern is a valid value, and it is required wherever the language zero-initializes (declarations without an initializer, omitted literal fields and elements, `box_zeroed(T)`, language).

**Integer(T).** A third compiler-satisfied prelude requirement with no operations, under the same rules as `Copy` and `Zeroable`: user code may not write `satisfy Integer`. It holds for exactly the integer types, the fixed-width types, `usize`, `isize` and the `c_*` types, and constrains type arguments such as the `I` of `T.checked_from(I, x)` and the `T` of `std/num`'s `parse_int`. It has no laws and gives a generic body no operation (H.5).

**G.4.1 Refinement of contracts.** A satisfying function may refine a contract only within what B.5 allows. It adds no extra promise.
- A bound `requires` must be implied by the requirement's `requires` (a weaker one is fine). A bound `ensures` must imply the requirement's `ensures` (a stronger one is fine).
- A satisfaction adds no law, `requires` or `ensures`. Its only extra lines are the modes B.5 already names.

**G.4.2 Loop invariants.** None. Loops are proved as recursive proof defs over the loop's recursion (C.4).
- There is no `invariant` clause. A loop property is proved by induction on a recursive `comptime fn` (C.4).
- A function that a proposition unfolds may contain a range `for` (section 8.5). The normaliser unfolds it as recursion over the range. An iterator `for` (language §8.5) is treated like a `while`: it needs a verified `decreases(e)`, otherwise the law records `termination of f`.
- The normaliser unfolds a `while` or C-style `for` iteration by iteration (C.3); it is stuck when the condition is neutral.
- If it unfolds a `while` or C-style `for` that has no verified `decreases(e)` (language §8.5; verified by the patterns of C.4), the law records "termination of f" (C.4, C.6) and the law is an assumption.

**G.4.3 Borrow certificates.** The borrow checker emits a certificate per function, and `judge` re-checks it.
- A certificate lists each borrow obligation (section 10) with the rule applied and its premises.
- It goes into the core file (D.3). `judge` re-checks it with its own rules.
- The core file also holds, for every function with a borrow certificate, its body in the core language (not only the functions a law unfolds). `judge` rebuilds the CFG from that body with its own lowering and rejects a certificate that does not map onto it, so CFG construction is not in the trusted base (language §10.12, borrow-checker.md §10.12). The Craft-to-core translation remains the known gap of D.3.
- The borrow rules stay trusted until borrow certificates are checked (D.3).
- Static `requires` discharges (C.3a) get their own *discharge certificates*, keyed to the borrow certificate's CFG. `judge` re-checks each one; until then they are reported as `main checker only` (C.3a, D.3).

**G.4.4 Checker API.** Checkers register by name. The result type a checker returns is `verdict`, and `diag` is the message type (B.6).
- A checker is registered under the name used by `by check(name)` (B.6). Names are unique.
- Built in: `verdict` and `diag` (B.6, D.2, FR-21.3). A checker only returns them.
- Built in: `lint` for whole-declaration checkers (B.6). It returns only `verdict` and `diag`.
- Not built in: `gen`. A checker may not emit code (FR-20.5). Generation stays with `quote` and `$` (section 3.2).
- Naming: the separate verification program is `judge` (D.3, `craft --judge`). `verdict` is only the result type, so the two words do not clash.
- The deprecated alias `fn @name` of `comptime fn name` is accepted during migration; the checker domain is named `lint`; FR-20.5 forbids `gen` for checkers.

**G.4.5 Gate strictness.** `--require=LEVEL` fails the build when any obligation is below LEVEL. Levels, strongest first: `proved`, `tested` (and `runtime`, ranked at the same gate tier), `assumed`. The default is `tested`.
- An obligation's level is the weakest of its own status and its assumption set (C.6). `proved assuming: a` has the level of `a`.
- `tested over D` is `tested`. A run-time `requires` check (`checked at run time`, B.4) is `runtime`, ranked with `tested` (accepted by default `--require=tested`, rejected by `--require=proved`). `assumed: reason`, `checked by name`, and `termination of f` are `assumed`.
- `open` and `failed` fail at every level. A below-level obligation exits 1 (D.2).
- The default build accepts `proved`, `tested`, and `runtime` obligations and rejects `assumed` ones. A project that wants full proofs passes `--require=proved`; one that wants no gate passes `--require=assumed`.

**G.4.6 `old(x)` and static `requires`.** `old(x)` in `ensures` is allowed for a `mut` parameter and gives the value at entry. `requires` is discharged statically at each call site by the C.3a judgment.
- `old(x)` appears only in `ensures`, for a `mut` parameter of copyable type (no `own`; C.5 still bars `ptr` and `gc` values from proofs).
- At a call, `requires` with arguments substituted is checked by `G |- req ==> b` (C.3a). If `b = true`, it is `proved` and no run-time check is emitted.
- If `b = false`, it is a compile-time error; otherwise it is a run-time check (`checked at run time`, level `runtime`, G.4.5).
- Ordinary call-site `requires` are discharged by C.3a in D.1 step 5 (not D.1 step 3); an `ensures` using `old(x)` on a function that writes through `mut` cannot be proved with `by proof` (C.5).

**G.4.7 Existentials.** A prelude dependent pair `exists(x: T, P(x))`, with intro and elim laws listed in the prelude (B.9).
- `P(x)` is a `token` (B.1). `exists_intro` takes a witness `w` and a proof of `P(w)`. `exists_elim` takes a proof of `exists` and a function `(x, h) => q` that proves `Q`, with `x` not free in `Q`.
- Both are prelude entries, so any law that uses them is `proved assuming: exists_intro` (C.6), never plain `proved`.
- The pair is erased (G.0 item 3). It exists only in propositions; no run-time code extracts the witness.
- As for `forall` (B.1), the bound type `T` of an `exists` must be a C.5-admissible value type (integers, `bool`, `char`, enums, structs, fixed arrays, read-only slices, `str`, shared borrows of these), not `prop`, `type`, a function type or a requirement. `exists` is written as the quantifier primary of `spec/grammar.md` §2.9, and its body must be a `prop`. Unlike `forall`, whose rules are core (C.2), `exists_intro` and `exists_elim` remain prelude functions, which is why laws using them are `proved assuming`.

### G.5 Type-level equality

A type may contain a term, so the checker decides when two types are equal.

**G.5.1 Terms allowed inside a type.** A type argument is a term of the C.3 language: literals, value parameters, primitive operations of §7.1, and calls to pure `fn` definitions. It may not contain `unsafe`, `foreign`, allocation, `mut` writes, `var` globals, or floats (the same exclusions as C.5). Type constructors (for example `Vec(A, n)` or `Array(T, N)`) are ordinary type-level functions that return a type. In the type of a run-time value, a term argument that determines layout (an array length) must have a compile-time value at each instantiation; a run-time value parameter may appear there only in propositions, laws, proof defs and type-level functions, which are never lowered (language §4.3).

**G.5.2 Type equality.** Two types are equal when they have the same type constructor and their term arguments are equal under C.3 (normal form, compared structurally up to renaming). Two primitive types are equal only when they are the same name. No subtyping is added beyond region subsumption of lifetimes (`spec/borrow-checker.md` §10.6, language §4.8), which never relates term arguments.

**G.5.3 Value-dependent calls.** A type that contains a call is normalised before comparison, using the facts in scope (C.3). The call is unfolded when C.3 allows it. If it stays neutral, the type is compared by its written form (the call, with normalised arguments). Two neutral types are equal only when their written forms match exactly; the checker never proves a neutral type equal to another by an arithmetic rule. Such a rule would be a prelude law (B.9), not a type-checker step.

**G.5.4 Failure.** A type comparison that needs a term with no normal form (trap or fuel) is reported as "type not comparable", not as a type mismatch. The user sees which call did not reduce.

**G.5.5 Effect on the trusted core.** G.5 adds no arithmetic. Type equality uses the same normaliser as C.3, so the trusted core grows only by the type-argument syntax and the constructor unfolding. The normaliser needs fuel for type-level unfolding too. Integer `+ - * / %` over `const` parameters in type arguments (`TensorView(a, T, R - 1)`) is compared with the integer operations the C.3 normaliser already has; it adds no new trusted arithmetic, and two arguments whose normal forms differ are unequal or neutral as in G.5.3.

**G.5.6 Compile-time calls in type constructors.** Type constructors take value arguments only through pure `fn` calls by default. Compile-time calls are enabled per type constructor by the item pragma `pragma(comptime_type_args)`, written immediately before the constructor's definition (language §3.1). A default build may import a file that opts in; the proof report lists each opted-in type constructor as an assumption (D.2, B.9). A neutral type where equality is needed is an error that asks for a fact; the checker never guesses equality of neutral types (G.5.3).

## H. Dispatch and coherence

Traits are propositions (G.0). A proof says that an implementation exists; it does not say which one a call uses or forbid a second one. This section adds those two rules. They are not propositions and are not checked by the proof checker.

**H.1 Satisfaction.** A satisfaction of a requirement `R(T1, ..., Tn)` is a proof term `p` of the proposition, together with the operations it names (the signatures in B.3). A satisfaction is the unit of dispatch: it is what a call selects.

**H.2 Coherence (rule C1).** For each requirement `R` and each tuple of concrete type arguments, at most one satisfaction may exist in the whole program. A second one is an error (E506). Two proofs of the same proposition are not a conflict in logic, but they can name different operations, so the choice of one must be fixed.
- **No overlap** (language). Generic satisfactions (B.5) are covered by the same rule through unification. Two satisfactions of one requirement *overlap* when their argument tuples unify after the parameters of each are renamed apart; `where` clauses are ignored, and lifetime parameters and lifetime arguments are ignored (a lifetime never distinguishes two satisfactions). A value argument (`[N]T`, `const n: u64`) unifies with a parameter, and with another closed term when the two are equal under G.5.2; two neutral terms that are not identical are treated as unifying, so a possible overlap is reported rather than assumed away. Two overlapping satisfactions are E506, even when their `where` clauses could never both hold. So `satisfy(T: type) R(Vec(T))` and `satisfy R(Vec(i32))` overlap, and `satisfy(T: type) R(T)` overlaps every other satisfaction of `R`. There is no specialisation and no negative reasoning: a satisfaction never wins over another by being more specific, and a `where` clause never makes two satisfactions disjoint. The diagnostic names both satisfactions, their units, and the unified argument tuple.
- **Determining requirements (functional dependencies; language; amended).** A requirement marks its *output* type parameters with `out` in its parameter list: `requirement Graph(G: type, out Node: type, out Edge: type)`. `out` is a contextual word only in a requirement's parameter list (`spec/grammar.md` §2.4); the parameters without `out` are the *inputs* (at least one, the first being the head for H.3) and the `out` parameters are the *outputs*, written last. An `out` parameter must be a `type` parameter. For any requirement `R(In_1,..., In_m, out Out_1,..., out Out_k)`:
 - **Uniqueness (C2 generalized).** Two satisfactions `satisfy R(A_1,..., A_m, B_1,..., B_k)` and `satisfy R(A'_1,..., A'_m, B'_1,..., B'_k)` whose *input* argument tuples `(A_1,..., A_m)` and `(A'_1,..., A'_m)` unify (parameters of the two renamed apart, `where` clauses and lifetimes ignored, as in **No overlap** above) are E506, whatever their `out` arguments are. For a requirement with no `out` parameter the whole tuple is compared, as before. Writing two satisfactions of `Graph` for one `G` with different `Node` or `Edge` is therefore E506.
  - **Improvement.** At a call or in a constraint, once the input tuple is concrete (or matched against an in-scope `where` fact or a unique satisfaction), the `out` arguments are those of the unique satisfaction: an omitted type argument in an `out` position is determined from the input arguments, so the item type of a `for` loop and the outputs of `Graph(G, out Node, out Edge)` need no annotation (`spec/type-inference.md` §3).
  - **Orphan rule.** H.3 is unchanged: it is checked on the requirement `R` and the head type of the first *input* argument `In_1`.
 - **Prelude requirements.** The prelude's six determining requirements are ordinary requirement declarations using `out` — there is no longer any list of hardcoded names: `Iterator(I: type, out T: type)`, `IntoIter(C: type, out I: type)` (language §8.5; at most one satisfaction per iterated type), `Deref(T: type, out U: type)` and `DerefMut(T: type, out U: type) where Deref(T, U)` (language §7.2: at most one per `T`, and `DerefMut`'s `U` equals `Deref`'s), `AsSlice(T: type, out E: type)` and `AsSliceMut(T: type, out E: type) where AsSlice(T, E)` (language §4.3). Their further rules stay: `Deref`/`DerefMut` are satisfied only in the type's own unit (H.3, place 2, user smart pointers included), the prelude does not satisfy them for `own(T)` or `gc(T)` so the built-in deref-borrow (language §7.2) and a user `Deref` never overlap, a type that satisfies `Deref` may not declare a method with a `self` receiver (E321), and a type may not satisfy both `AsSlice` and `AsStr` (E506, "range-index view satisfied twice", checkable per unit). Any other prelude requirement has no `out` parameter.

**Plain(T)** (language §4.3a, §13.1, generics.md §3). A compiler-provided structural prelude requirement with no operations, under the same rules as `Copy`: user code may not write `satisfy Plain` (E506, compiler-owned domain). It holds for exactly the plain inert value types (no borrow or lifetime, no `gc` handle, no `Drop`; hence `Copy`), and it is the bound every generic `union` type parameter carries so that the untagged-union field rules of generics.md §3 are checked at the declaration rather than at each instantiation.

**H.3 Where a satisfaction may be written (orphan rule, revised by).** A satisfaction `satisfy R(T1,..., Tn)` is legal in exactly two places:
1. the unit that declares the requirement `R`; or
2. the unit that declares the head type of the first argument `T1` (language): strip transparent wrappers from the outside, one at a time; the first declared `struct` or `enum` constructor reached is the head (so `satisfy Show(Vec(Point))` belongs to the unit of `Vec`, not of `Point`, and `satisfy(a: lifetime, T: type) IntoIter(ref(a, Vec(T)), VecIter(a, T))` belongs to the unit of `Vec`). The transparent wrappers are `ref`, `mut`, `own`, `gc`, `[]T`, `slice_mut(a, T)` and `[N]T`; peeling is one deterministic walk, so a type has at most one head. Reaching a non-transparent builtin first (`dyn_ref`/`dyn_mut`/`dyn_own`, tuples, function and closure types, `ptr(T)`) or a type parameter means there is no head. When `T1` has no head (`satisfy(T: type) R(T)`, `satisfy R((i32, i32))`, `satisfy R([]i32)`), place 1 is the only legal place.

Anywhere else it is E507. Consequences and limits:
- A user requirement may be satisfied for primitives, `str`, slices, arrays and library types in the requirement's own unit (place 1). A prelude requirement is still satisfied for primitives only in the prelude, because the prelude declares both (G.4.0).
- `Drop` (language §9.8), `unsafe satisfy Send/Sync` (language) and methods (language §6.7) are not moved by this rule: they are written only in the unit that declares the type, because they describe the type's own representation. Their first argument must be the declared type itself, never a wrapper: `satisfy Drop(ref(a, Vec(T)))` and `unsafe satisfy Send(own(Vec(T)))` are E507 everywhere.
- Overlap through wrappers: a generic `satisfy(a: lifetime, T: type) R(ref(a, T))` has no head (its first peel reaches a parameter), so it lies in `R`'s unit only; a head unit that imports `R` sees it and a satisfaction of `R(ref(a, Vec(i32)))` there is E506, as in the existing "one has no head" case. A wrapped form and the unwrapped form never unify (different outer constructors), so `R(Vec(T))` and `R(ref(a, Vec(T)))` do not overlap.
- A C aggregate read by `cinclude` still needs a Craft wrapper before it can be satisfied or given methods (language §13.3), in either place.
- **Why C1 still holds per unit.** For one satisfaction head `R(T1,...)`, the two legal places are the unit of `R` and the unit of `T1`'s head (found by peeling transparent wrappers, so `ref(a, Vec(T))` has the head of `Vec`). To write the satisfaction, a unit must name both, so the other unit must be imported. Import cycles are an error (language §2.1, `spec/modules-and-tooling.md` §1), so at most one of the two units can see the other, and a second satisfaction in the other place cannot be written. When both are the same unit, C1 is checked there. The same argument covers overlap: two overlapping satisfactions either share the head of their first argument, so each lies in `R`'s unit or that head's unit, or one of them has no head and lies in `R`'s unit. In every case the unit compiled later imports the other's interface and sees the earlier satisfaction. C1, including the overlap check, is therefore checked when each unit is compiled.
- **Link-time check.** Each unit's interface lists every satisfaction it writes, with its requirement, its full argument tuple and its parameters (language §2.1), so the link step can test overlap by unification, not only by heads. The final link step (`craft link`, or the build driver) checks C1 again across all units of the program and reports E506 with both units. This catches stale or hand-assembled builds; it never accepts a program that the per-unit check rejected.

**H.4 Dispatch (rule D1).** A call to an operation of a requirement is resolved at compile time, at each instantiation (language 9.8), by:
1. substituting the concrete type arguments into the call's requirement;
2. finding the satisfaction whose argument tuple matches those arguments, by one-way matching of its parameters (by the no-overlap rule of H.2, at most one candidate matches);
3. checking that candidate's `where` clause with the matched parameters substituted, recursively by this same rule; if no candidate matches, or the only candidate's `where` clause fails, the call is E505, naming the requirement, the arguments and, in the second case, the failing clause. There is no fallback to another satisfaction, with one exception: the "satisfies `Iterator`" test of the iterator `for` is a query, and a match whose `where` clause fails counts there as not satisfied and falls through to `IntoIter` (language §8.5). A resolution that reaches the same requirement and arguments again while checking its own `where` clauses is a cycle and is E505, which names the cycle;
4. calling the operation the satisfaction names, instantiated with the matched parameters.

Every instantiation H.4 resolves is well-formed: a type `S(A1,..., An)` in it has already passed the `where` clause of `S`'s declaration (language §9.8), so H.4 does not re-check it. A generic function that calls `R` operations is resolved at each instantiation, not at its definition. If no satisfaction exists for an instantiation, the error is reported at the call site, with the requirement and the type arguments that failed.

**H.5 Method-call syntax.** A method call `c.m(args)` is sugar for the qualified call `C.m(adj(c), args)` to the method declared `fn C.m` in the unit that declares `C` (language §6.7); there is no synthetic built-in requirement. Uniqueness is enforced by §6.7's duplicate-declaration rule, visibility by `pub` (§6.6), receiver adjustment by §6.7's receiver table (respecting deref-borrowing in §7.2, deep `const` on `own(T)`, and E001 on `^gc(T)`), and contracts by B.4 as an ordinary call. Calling `x.m()` on an abstract type parameter `T` is an error: only operations listed in `T`'s requirements are in scope. H.2 and H.4 apply to source requirements only.

**H.6 No run-time dispatch.** Because propositions and proofs are erased (G.0, item 3), a satisfaction is chosen at compile time and there is no run-time choice of implementation. An operation that must be chosen at run time is passed as an ordinary argument. The single exception is the fat-pointer trait objects (`dyn_ref(a, R)`, `dyn_mut(a, R)`, and `dyn_own(R)`) of `spec/generics.md` §5: each is built at compile time for one (requirement, type) pair, its vtable carries no type identity. (Dynamic method dispatch on `Dyn` in dynamic files is a runtime-library feature in `spec/dyn.md`.)

**H.7 Proof report.** A failure of C1 or of D1 is reported with the two satisfactions (or the missing one), their units, and the requirement's arguments. A method-call failure reports `C.m`, its declaring unit, and the receiver mode. The proof report lists every satisfaction the proof used, so a reader sees which implementation a guarantee depends on.

**H.8 Worked example.** `requirement Ord(T) where PartialOrd(T) {... laws }` (B.3). In the prelude unit `prelude/ints.craft` (a compiler-provided unit, language §3.1): `satisfy Ord(i8) {... }` (primitive types are satisfied only in the prelude, G.4.0). In unit `user.craft`: `satisfy Ord(i8) {... }` is an error under H.3 (neither `Ord` nor `i8` is declared in `user.craft`), and a second satisfaction in `prelude/ints.craft` is an error under C1. A call `max(a, b)` with `a: i8` resolves at the instantiation to the satisfaction in `prelude/ints.craft` (H.4). In unit `show.craft`, which declares `requirement Show(T: type) { fn show(x: T) -> str(static); }`, `satisfy Show(i32) {... }` is legal (place 1 of H.3); the same line in any other unit is E507. In unit `std/vec`, `satisfy(a: lifetime, T: type) IntoIter(ref(a, Vec(T)), VecIter(a, T)) {... }` is legal (place 2: peeling `ref` reaches `Vec`); the same line in a user unit is E507. The prelude must not add a blanket `satisfy(I: type, T: type) IntoIter(I, I) where Iterator(I, T)`: "already an iterator" stays a step of the `for` loop rule (language §8.5), because such a blanket would overlap every other `IntoIter` satisfaction (H.2).

**Placement rules under H:**
- H.a: a satisfaction may live in the unit that declares the requirement or in the unit that declares the head type of its first argument, found by peeling transparent wrappers (H.3, language). `Drop` (including `unsafe satisfy Drop` with `pragma(may_dangle)`), `unsafe satisfy Send/Sync` and methods stay in the type's unit.
- H.b: C1 cannot be turned off. D1 reports every matching satisfaction as an error, not only the first.

## I. Library rule patterns

Common rule patterns are written once as library functions in Craft, and user proofs include them. A pattern is a `comptime fn` proof def or a law, so it has the same checking as any user proof.

**I.1 What a library pattern is.** A pattern is a proof def that takes a motive (a proposition-valued function), the parameters it needs, and returns a proof of a general proposition. Induction principles (G.3) are the first patterns. Others, to be written as needed: congruence over a constructor, case analysis on a `match`, and the reflexive and symmetric closure of `eq`.

**I.2 Inclusion.** A user proof includes a library pattern with the same `include` call as any other library code (`include(std/induct.craft)`). `include` is a compile-time function, `comptime fn include`, and its calls carry no `@` (§1.5). Inclusion imports the pattern's unit (language §2.1): its `pub` laws and proof defs become usable through the unit's interface, with their statuses; it does not copy text, and the pattern is not re-checked in the importing unit (I.3).

**I.3 Checking.** A pattern's own proof is checked once, when its library is compiled, by the checker of section D. A user proof that applies a pattern checks only the application: the motive, the arguments, and the result type. The pattern's proof obligations appear in the proof report as the pattern's name and its unit.

**I.4 Trust.** A pattern proved by the checker adds nothing to the trusted core. A pattern that relies on a prelude law (B.9) lists that law in its own assumption set, so a user who applies it sees the assumption in their report.

**I.5 Inclusion and specialisation.** Library proof patterns are found by the same `include` search as code; the search order is stated once, in language.md §3.3. A pattern is specialised only by applying it, never by re-proving it: a user instantiates the pattern's motive and arguments, and the checker checks that application (I.3).
