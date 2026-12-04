# Proposal: Method Calls Are Not Requirement Dispatch

Status: **Decided: Option A (2026-12-04)**
Affects: `spec/rules.md` §H.2, §H.4, §H.5, §H.7; `spec/language.md` §6.7, §7.2, §9.8.

## Problem

§H.5 says:

> A method `c.area()` is a call to the method declared for `c`'s type constructor in the unit that declares that type (H.3). It follows the same dispatch rule as H.4, with the requirement left implicit. Methods declared on a type are satisfactions of a built-in requirement that lists the methods, so the same C1 and D1 rules apply.

H.4's rule is: substitute type arguments into *the call's requirement*, find the unique satisfaction, call the operation it names. A method call has no requirement in the source, so the sentence asks the reader to invent one. Four things are then undefined:

1. **The built-in requirement's identity.** Is it one per type (`Methods(Circle)`), one per method (`Method(Circle, area)`), or one global? Its parameter list matters: H.4 dispatches on `(requirement, type arguments)`, so `Methods(Circle)` and `Methods(T)` with `T` a type parameter are different things. Nothing says whether it is nameable, whether it has law lines, or which unit declares it.
2. **Receiver adjustment.** Language §6.7 declares `self` as an explicit first parameter with an explicit type and says `Circle.area(&c)` is the same call as `c.area()`. That fixes one case: a `ref(T)` receiver takes `&c`. It does not say what happens for `self: T` (copy? move?), `self: ^T` (auto-`^c`? error?), or `c: own(T)` / `c: ref(T)` / `c: mut(T)`. H.4 dispatches on type arguments, not on receiver mode, so it cannot decide this.
3. **Which requirement wins.** A type may satisfy a requirement `Shape` with an operation `area` and also declare a method `fn Circle.area`. `c.area()` then has two candidate implementations. §H.5 says the requirement is "left implicit", which does not say which one is left implicit; §B.5 lets a satisfaction bind `area` to a *different* function, so the two can disagree.
4. **What obligation a method call creates.** §B.4 makes every call to a function with `requires` an obligation, and §B.5 makes a satisfaction's law lines obligations. H.5 says "the same C1 and D1 rules apply", which covers uniqueness only, not contracts. Nothing says that `c.area()` creates the same `requires`/`ensures` obligation as `Circle.area(&c)`.

There is also the generic case: inside `fn f<T: Ord>(x: T)`, a call `x.compare(y)` cannot be resolved, because `T` is abstract and methods are not part of `Ord`'s signature. H.5 in its current form does not exclude it, and an implementation that monomorphises might silently accept it.

## Options

### A. Methods are sugar for qualified calls; no built-in requirement

Delete the built-in-requirement sentence. `c.m(args)` is resolved to the unique method `m` declared for the type constructor of `c`'s static type (after at most one deref-borrowing step, §7.2), then rewritten to `Type.m(receiver, args)` with the receiver adjustment table below. The duplicate-declaration rule of language §6.7 already provides uniqueness, so C1 has nothing to add.

- Pros: no synthetic requirement; one dispatch rule (the declaration), no coherence machinery for something that is structurally unique; the receiver table is written once and used by both spellings; contracts follow §B.4 because the rewritten call is an ordinary call; generic bodies cannot call methods on `T`, which is the intended restriction; nothing new appears in Annex A.
- Cons: H.5's "same C1 and D1 rules apply" sentence must go; methods do not participate in the "one satisfaction per requirement" story, so a later trait-object design has no hook (H.6 keeps that **TBD** anyway).

### B. One built-in requirement per type

`Methods(T)` is a compiler-declared requirement whose operations are exactly the methods declared for `T`. Its single satisfaction is the set of those declarations; C1 reduces to the §6.7 duplicate rule.

- Pros: uniform vocabulary with B.3/H.2; a place to attach law lines later; "the requirement left implicit" becomes literally true.
- Cons: the requirement has no source spelling, so it needs rules for its name, parameter list, declaration unit and visibility; its operation set grows with every method, so it is not a fixed signature list like every other requirement; the "unique satisfaction" is vacuous, since the type's own declarations are the satisfaction; H.7 would report a synthetic requirement name to users.

### C. Methods are implicit satisfactions of named requirements

A method is only legal if some requirement's signature line matches it, and the declaration is an implicit satisfaction of that requirement.

- Pros: no anonymous requirement; method laws come from the requirement's law lines.
- Cons: a method not required by any requirement is illegal, which rejects plain helpers (`Point.norm()`); several requirements can list `area`, so the identity problem returns; it forces users to write a requirement for every method.

## Recommendation

**Option A**, with these statements replacing §H.5:

1. **Resolution.** `c.m(args)` resolves on the static type of `c`. After at most one deref-borrowing step (§7.2) the type constructor is `C`; the method is the one declared `fn C.m` in the unit that declares `C` (language §6.7). No declaration is an error naming `C.m` and the declaring unit; two are already an error at the second declaration.
2. **Visibility.** A call from outside the declaring unit requires the method to be `pub`; otherwise the error names the private method and its unit (language §6.6).
3. **Receiver adjustment.** `c.m(args)` rewrites to `C.m(adj(c), args)` according to the declared `self` mode and the static type of `c`:

   | `c` type | `self: T` | `self: ref(T)` | `self: mut(T)` |
   |---|---|---|---|
   | `const T` | copy if `Copy`, else move | `&c` | error (const) |
   | `var T` | copy if `Copy`, else move | `&c` | `^c` |
   | `ref(T)` | error (write `C.m(*c)` if `Copy`) | `c` | error (shared borrow) |
   | `mut(T)` | error (write `C.m(*c)` if `Copy`) | reborrow as `ref(T)` (§7.2) | reborrow as `mut(T)` (§7.2) |
   | `const own(T)` | move (if not `const`-pinned) / error | deref-borrow `&*c` (§7.2) | error (deep `const`, §7.2) |
   | `var own(T)` | move | deref-borrow `&*c` (§7.2) | deref-borrow `^*c` (§7.2) |
   | `gc(T)` | error (cannot move out of `gc`) | deref-borrow `&*c` (§7.2) | error (E001, no `^g` in safe code) |

   In every case the adjusted argument must pass the ordinary type and borrow checks for `C.m`.
4. **Contracts.** The rewritten call is an ordinary call, so §B.4's obligation and §B.5's contract rule apply unchanged. A method with an `ensures` clause therefore creates the same obligation as the qualified spelling.
5. **Generics.** `x.m()` where `x` has type parameter `T` is an error: only the operations listed in `T`'s requirement are in scope. The diagnostic says to write the requirement operation or add it to the requirement.
6. **No built-in requirement.** H.2 and H.4 are unchanged for source requirements; H.5 no longer claims a synthetic one. H.7 reports the method's `C.m` name and unit, not a requirement.

If the "uniform with requirements" argument is judged stronger than the extra rules, choose **B** and then define its name, parameters, unit and visibility in full; the receiver table and the generic rule are needed under B as well.

## Spec changes required

- `spec/language.md` §6.7: the receiver adjustment table, the `pub` requirement, and the generic restriction, stated as the meaning of `c.m()`; keep `C.m(&c)` as the equivalent spelling.
- `spec/language.md` §7.2: one sentence that deref-borrowing on `own(T)`/`gc(T)` is what makes `c.m()` work with a `ref(T)` receiver.
- `spec/rules.md` §H.5: replace the paragraph per Option A; leave §H.4 and §H.2 for source requirements only.
- `spec/rules.md` §H.7: method-call failures report `C.m`, the unit and the receiver mode.