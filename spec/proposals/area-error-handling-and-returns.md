# Proposal: Error Handling, Error Objects, Multiple Returns, and `setjmp`/`longjmp`

Status: **Open (needs a decision)**
Affects: `spec/language.md` §4.3b, §6.3, §8.7, §8.9, §10.3; `spec/borrow-checker.md` §10.3.

## Problem

SafeC currently has only two error mechanisms:
- **Traps** (unrecoverable abort on bounds violation, division by zero, or failed `requires`).
- **Tagged `enum` values** returned manually (no standard `Result` type, no propagation sugar, no multiple-return syntax, and no rule for `setjmp`/`longjmp`).

Four related design questions need a unified decision:
1. **Values vs exceptions:** should recoverable errors be returned as values (`Result(T, E)` / `(T, E)`) or thrown via stack unwinding (`try`/`catch` or `setjmp`/`longjmp`)?
2. **Multiple returns:** should SafeC support tuple/multiple returns (`fn f() -> (i32, Err)` and `const (v, e) = f();`)?
3. **Error objects:** should errors be plain enums/codes, or rich error objects carrying message, span, and cause chain?
4. **`setjmp`/`longjmp`:** C99 provides `<setjmp.h>`, which bypasses `own(T)` scope-end drops (§10.3) and leaks memory if jumped across owned locals.

## Options

### A. Tagged-union `Result(T, E)` + `?` propagation + optional tuple returns; no exceptions; `setjmp`/`longjmp` `unsafe`-only
- **Recoverable errors:** standard `enum Result(T, E) { Ok(T), Err(E) }` with postfix `?` propagation (`area-control-flow-and-ergonomics.md`). Unlike Go's `(T, err)`, a tagged union makes it impossible to read `T` when `Err` occurred.
- **Multiple returns (independent of errors):** allow lightweight anonymous tuple returns `(A, B)` with destructuring `const (a, b) = f();` (lowered to a C99 `struct`), useful for `(quot, rem)` or `(val, found)` without conflating them with error handling.
- **Error objects:** define a `libsafec` `Error` requirement (`fn message(self: &Self) -> str;`) plus a standard `ErrObj` (`own`/`gc` boxed message + code + optional cause) for applications that want rich context, while low-level/embedded code uses zero-allocation `enum` error codes.
- **`setjmp`/`longjmp`:** allowed only inside `unsafe` (via `cinclude(<setjmp.h>)`), with the explicit rule that jumping out of a scope containing live `own(T)` locals leaks them (undefined in safe code, same restriction as `goto` in §8.6).
- Pros: zero hidden control flow (design rule 2); 100% compatible with `own(T)` drops (`borrow-checker.md` §10.3) and strictly-conforming C99; works in embedded/no-heap targets.
- Cons: functions that can fail must declare `Result(T, E)` in their signature.

### B. Go-style multiple returns `(T, Error)` as the primary error mechanism
- Every fallible function returns `(T, Error)` where `Error` is a nullable/enum error value.
- Pros: familiar to C/Go developers; no generic `Result` needed.
- Cons: caller can forget to check `err` and read a zeroed/uninitialized `T`; if `T` is `own(U)`, constructing a dummy `own(U)` on the error path is impossible without making `own(U)` nullable.

### C. Exceptions (`try`/`catch`/`throw`) lowered via `setjmp`/`longjmp` or return-flag unwinding
- Every throwing function lowers to either a `setjmp` frame or a hidden error-return out-parameter, running `own(T)` drops on unwind.
- Pros: separates happy path from error path.
- Cons: hidden control-flow edges violate design rule 2; `setjmp`/`longjmp` has high overhead and breaks C99 `volatile` rules for locals; hidden unwind paths complicate `borrow-checker.md` §10.7 and `rules.md` §C.3a.

## Recommendation

**Option A.** Use `Result(T, E)` + `?` for recoverable errors (sound with `own(T)` and zero hidden control flow), add `(A, B)` tuple returns as a general-purpose feature independent of errors, provide `Error`/`ErrObj` in `libsafec` for rich error objects, and restrict `setjmp`/`longjmp` to `unsafe` with documented drop-bypass semantics.