# std/proof: proof-producing algebraic tactics and calculation chains (scaffold)

Tier: compile-time (`spec/stdlib.md` §5; Step 7 proof checking only, zero run-time cost; no binding)
Depends on: none
Replaces: none

## 1. Purpose and scope

`std/proof` is the intended home of user-defined proof-producing tactics described by `spec/rules.md` §B.6 and `spec/language.md` §9.9: an algebraic ring normalizer (`ring`) for wrapping-integer ring expressions, and an equational-reasoning calculation-chain tactic (`calc`). A tactic is a `comptime fn` checker named by `by check(name)`; it returns the built-in compile-time `verdict` value (`Pass | Fail([]diag) | Proof(token)`), and returned proof tokens are checked by the core checker and re-checked by `craft --judge` with no trusted-computing-base growth.

The module is currently a **scaffold**, not a complete tactic implementation. The compiler does not yet expose the built-in `Goal`/`PropAst`/`verdict`/`diag` compile-time types or dispatch `by check(name)` to Craft `comptime fn` checkers (the proof engine has C-registered checker callbacks, but no source-language checker ABI). The module therefore exposes only its stable checker-name descriptors; it deliberately declares no module-local verdict enum, because a user-defined enum would conflict with the normative built-in `verdict` and its append-only variant order `Pass, Fail, Proof`.

## 2. Import

```craft
use proof = include(std/proof.craft);
```

The import brings the descriptor functions below into scope under the alias. It has no runtime code, no C linkage, no allocation and no binding capability requirement, so it is usable on freestanding and hosted targets alike.

## 3. Types

None. In particular, this module declares no verdict, diagnostic, goal or proposition type: `verdict`, `diag`, `Goal`, `PropAst`, `ParamInfo` and `HypInfo` are compiler-provided compile-time types (`spec/rules.md` §B.6). A future proof-producing checker uses those built-in types and the normative variant order:

```
verdict = Pass | Fail([]diag) | Proof(token)
```

## 4. Protocols

None.

## 5. Functions and methods

### Current descriptor API

```craft
pub comptime fn ring_name() -> str(static);
pub comptime fn calc_name() -> str(static);
```

- `ring_name()` returns the static string `"std/proof.ring"`.
- `calc_name()` returns the static string `"std/proof.calc"`.

Both are pure, O(1), allocation-free and trap-free; they expose the stable checker names so a future compiler-side registration and diagnostics can refer to the same spelling. They are descriptors, not checkers, and do not satisfy `by check(name)` by themselves: `by check(ring_name)` names a checker (`ring_name`), not the returned string.

### Normative target API (pending compiler support)

Once `Goal`/`verdict`/`diag` and `by check(name)` comptime dispatch are implemented, this module is to provide:

```craft
pub comptime fn ring(goal: Goal) -> verdict;
pub comptime fn calc(goal: Goal) -> verdict;
```

- `ring(goal)` normalizes the elaborated target proposition over wrapping integer arithmetic using ring axioms (associativity, commutativity, distributivity, additive/multiplicative identity and negation) and returns `Proof(token)` when it can synthesize a core `rewrite` proof from `prelude/laws.craft`, `Pass` only when a trusted syntactic check accepts the goal, or `Fail(diags)` naming the unproved step. It is untrusted: a returned proof is checked by the core checker and `craft --judge`.
- `calc(goal)` elaborates a top-to-bottom equational chain into nested core `rewrite` applications and returns the corresponding `verdict`.
- Both take the elaborated `Goal` (value parameters, hypotheses, target `PropAst`, and original declaration) as in `spec/rules.md` §B.6; they may read the program but may not mutate types, ownership, access or lifetimes (`FR-20.5`).

Because these signatures are not yet declarable, this module does not fake them or provide a substitute `Pass`/`Proof`/`Fail` enum. The descriptor functions remain the complete public surface until the compiler checker ABI lands.

## 6. Errors

None at run time: both current functions are total and return a `str(static)`. Future tactics report rejection with `Fail([]diag)` inside `verdict`; malformed checker declarations are the compiler's ordinary diagnostics for `comptime fn`/`by check(name)` (`spec/rules.md` §B.6).

## 7. Safety

No `unsafe` surface. No `unsafe implement`. No allocation. Importing and calling the descriptors cannot change program state or compile-time state.

## 8. C lowering and platform

The module emits no C definitions and links no libcraft archive. `ring_name`/`calc_name` live only in the compile-time interface (`.crafti`) and lower to nothing at run time; the descriptor strings are compile-time string constants. Behaviour is identical on every target, including freestanding targets without a C library.

## 9. Examples

```craft
use proof = include(std/proof.craft);

const RING: str(static) = proof.ring_name();   // "std/proof.ring"
const CALC: str(static) = proof.calc_name();   // "std/proof.calc"

fn main() -> i32 { return 0; }
```

The future checker spelling is `by check(<name>)` where `<name>` is a registered checker identifier; the intended module entry points are `std/proof.ring` and `std/proof.calc` (`spec/rules.md` §B.6). They are not usable as checkers until compiler support for `Goal`/`verdict`/`diag` and comptime checker dispatch is present.
