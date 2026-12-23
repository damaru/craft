# Craft Error Handling, Multiple Returns, and `setjmp`/`longjmp`


Related: `spec/language.md` (§1.4, §4.3b, §6.3, §8.7, §8.9), `spec/borrow-checker.md` (§10.3), `spec/generics.md` (§1).

---

## 1. Error model: values, not exceptions

Craft has **no exceptions** and no hidden stack unwinding. Recoverable errors are returned as values using the prelude tagged union `Result(T, E)`, defined with `Option(T)` in `spec/language.md` §4.3c:

```
enum Result(T: type, E: type) { Ok(T), Err(E) }   // prelude, language.md §4.3c
```

- The prelude variants `Ok`, `Err`, `Some` and `None` are written unqualified (language.md §4.3c); variants of user enums stay qualified.

- **Unrecoverable faults** (out-of-bounds index, division by zero, failed `requires`) remain traps (`spec/language.md` §14.4): they end the program and cannot be caught.
- Because errors are ordinary return values, `own(T)` scope-end drops (`spec/borrow-checker.md` §10.3) run deterministically on every early exit with zero hidden control flow.

---

## 2. Happy-path syntax sugar (`or` and `?`)

One new reserved keyword, `or`, serves both type position and short-circuit fallback expressions (Craft uses `||` for boolean OR, so `or` has no conflict):

### 2.1 Type sugar: `T or E`
- `T or E` is sugar for `Result(T, E)`.
- `or` is **non-associative** in type position: nesting requires explicit parentheses (`(A or B) or C`).

### 2.2 Propagation: postfix `?`
- `expr?` (where `expr: Result(T, E)` and the enclosing function returns `Result(U, E)`) desugars to:
  ```
  match expr {
      Ok(v) => v,
      Err(e) => { return Err(e); }
  }
  ```
- **Error conversion.** When the operand is `Result(T, F)` and the enclosing function returns `Result(U, E)` with `F` different from `E`, the `Err` arm is `Err(f) => { return Err(ErrFrom.from_err(f)); }`, using the prelude requirement

  ```
  requirement ErrFrom(E: type, F: type) { fn from_err(f: F) -> E; }
  ```

 A satisfaction is written under the orphan rule (`spec/rules.md` §H.3), normally in the unit that declares the target error type `E`. There is no identity satisfaction: when `F` and `E` are the same type no conversion is inserted. Whether `F` differs from `E` is a **type comparison made before any satisfaction lookup**: the compiler compares the two types first, and only when they differ does it look for `ErrFrom(E, F)`. So the identity case never consults the satisfactions, and an `E` such as `own(ErrObj)` needs no `ErrFrom(own(ErrObj), own(ErrObj))` (the generic `ErrFrom(own(ErrObj), F) where Error(F)` of `std/errobj` is never asked about the identity case). A missing satisfaction is E505 at the `?`, naming `ErrFrom(E, F)`.
- **`From` fallback.** If no `ErrFrom(E, F)` satisfaction exists, `?` looks
  for a visible `From(E, F)` satisfaction (`std/convert.craft`) and inserts
  `From.from(f)` instead. The two requirements are independent, so this never
  creates a coherence overlap with concrete `ErrFrom` satisfactions; when
  both exist, `ErrFrom` is used. If neither exists, the missing-satisfaction
  diagnostic is E505 at the `?`.
- Also valid on `Option(T)` inside a function returning `Option(U)` (`None => { return None; }`).
- `?` never converts between `Option` and `Result`: `?` on an `Option` in a function returning `Result`, or the reverse, is a type error (E300; it was listed as E301, which is the `Zeroable` code). The conversions are written with the prelude methods `o.ok_or(e)` and `r.ok()` (`spec/language.md` §4.3c).
- On `Result(void, E)`, `r?` has type `void` and is used as a statement (`spec/language.md` §4.3c).
- Every early-exit point is explicit in the source; all owner locals (`own(T)` and `Drop` types) in exited scopes are dropped in reverse declaration order (`borrow-checker.md` §10.3).

### 2.3 Short-circuit fallback: `expr or fallback`
- Works on both `Result(T, E)` and `Option(T)`:
  - `expr or fallback` evaluates `fallback` **only** when `expr` is `Err(_)` or `None`, yielding `T`.
 - `expr or else (e) {... }` binds the error `e: E` (the pattern may be `_`) for inline recovery or divergence. The handler is a block, not a closure: `return`, `break` and `continue` inside it leave the enclosing function or loop, and owner drops and `defer`s of the scopes exited run as for any early exit (`spec/control-flow.md` §1). The block's value has type `T`, or the block diverges. On an `Option`, the form is `expr or else {... }` with no binder. (The earlier spelling `expr or (e) => {... }` is withdrawn: closure syntax with a non-local `return` was misleading.)
- Precedence: `or` is the loosest expression operator (level 11 of `spec/language.md` §7.1): looser than `?`, every binary operator and `||`. It is non-associative, so `a or b or c` needs parentheses. Assignment is a statement (§7.1), so `x = e or d;` assigns `e or d`.

```
use io = include(std/io.craft);
use json = include(std/json.craft);

enum AppErr { Io(IoErr), Json(JsonErr), BadPort }

satisfy ErrFrom(AppErr, IoErr)   { const from_err = (e: IoErr) -> AppErr => AppErr.Io(e); }
satisfy ErrFrom(AppErr, JsonErr) { const from_err = (e: JsonErr) -> AppErr => AppErr.Json(e); }

fn load_port(path: str) -> u16 or AppErr {
    const raw = io.read_file(path)?;                          // IoErr converted by ErrFrom
    const cfg = json.parse(raw[..])?;                         // JsonErr converted by ErrFrom
    const port = cfg[Dyn.from("port")].try_as_i64().ok_or(AppErr.BadPort)?;
    if port < 1 || port > 65535 { return Err(AppErr.BadPort); }
    return Ok(port as u16);
}

fn main() -> i32 {
    const port = load_port("cfg.json") or 8080;
    const port2 = load_port("alt.json") or else (e) {
        match e { AppErr.BadPort => { return 2; } default => { 8080 } }
    };
    return 0;
}
```

- `io.read_file` returns `Result(Vec(u8), IoErr)` and `json.parse` returns `Result(Dyn, JsonErr)` (`spec/modules-and-tooling.md` §2); `try_as_i64` returns `Option(i64)` (`spec/dyn.md` §2.3), turned into a `Result` with `ok_or` before `?`.

---

## 3. Error objects (`libcraft`)

- Low-level and embedded code uses zero-allocation `enum` error codes directly as `E`.
- For applications that want rich error context, `libcraft` defines:
 - `requirement Error(T: type) { fn message(a: lifetime, self: ref(a, T)) -> str(a); }` in `std/error` (Tier 1, no imports beyond the prelude; a library requirement, not a prelude one) (the message borrows from the error value, or is a literal `str(static)`, `spec/language.md` §4.4)
 - `ErrObj`: an owned error object. It is a plain struct in `std/errobj` (Tier 2, split from `std/error` so that `std/error` needs no `String`), not GC-backed and not GC-carrying (`spec/language.md` §11.4), so it may hold owners:

    ```
    pub struct ErrObj {
        code: i64,
        msg: String,                     // owned copy of the message (std/str, memory.md §4a)
 at: Location, // source span (std/meta): filled by new_at or errobj.here, empty from new
        cause: Option(own(ErrObj)),
    }
    ```

 `ErrObj.new(code: i64, msg: str(a)) -> own(ErrObj)` copies the message into a `String` (`String.from_str`) and allocates the object with `box` (both mechanisms are named by the API, `spec/language.md` §11.1); `e.with_cause(c: own(ErrObj)) -> own(ErrObj)` chains a cause. `new` records an empty span in `at`, because a plain function cannot see its caller; `ErrObj.new_at(code, msg, at: Location)` takes it explicitly and the `comptime fn` front-end `errobj.here(code, msg)` (was `error.here`) fills it at the call site. `ErrObj` satisfies `Error`; `message` returns `self.msg.as_str()`, a `str(a)` with the receiver's lifetime. It is an owner: it is not `Copy`, and dropping it drops the message and the cause chain in reverse field order. `own(ErrObj)` is the usual error type `E` for applications.

---

## 4. Multiple return values (tuples)

Independent of error handling, functions may return anonymous tuples `(A, B,...)` with destructuring bindings. Tuples are defined in `language.md` §4.3d: two or more elements, fields `t.0`, `t.1`,..., and `const (a, b) = e;` / `var (a, b) = e;` destructuring.

```
fn divmod(a: u64, b: u64) -> (u64, u64) {
    return (a / b, a % b);
}

const (q, r) = divmod(17, 5);
```

- Lowers directly to a C99 `struct` with positional fields `_0`, `_1`,... (`language.md` §4.3d).
- Ownership, `Copy`, `Zeroable` and drop rules are structural, as for structs (`language.md` §4.3d, `borrow-checker.md` §10.1–§10.3).

---

## 5. `setjmp` and `longjmp`

- `cinclude(setjmp.h)` does not translate `setjmp` (C99 allows it to be only a C macro) or `jmp_buf` (an array type), and `prelude/c99.craft` has no entry for either (`language.md` §13.4). The only interface is the `libcraft` module `std/setjmp`:

  ```
  use sj = include(std/setjmp.craft);
 pub struct JmpBuf; // intrinsic type declaration (language.md §3.1); lowers to struct { jmp_buf b; } (§6.8 name)
  // compiler intrinsic, lowered inline to setjmp(buf->b):
  pub unsafe fn setjmp(buf: ^JmpBuf) -> c_int;
  pub unsafe fn longjmp(buf: &JmpBuf, val: c_int) -> void;   // lowers to longjmp(buf->b, val); never returns
  ```

 - `JmpBuf` is a storage-only type: `Zeroable` (so `var jb: sj.JmpBuf;` declares one), not `Copy`, not `Send`, not `Sync`, and it needs no drop. It has no field list, so it has no struct literal; it is created only by a zero-initialised declaration. It is a compiler-known type (the intrinsic type form of `spec/language.md` §3.1): the compiler gives it `Zeroable` and none of `Copy`, `Send`, `Sync`, `Drop`, and `std/setjmp` is a compiler-provided unit (`spec/modules-and-tooling.md` §5). It is not C-ABI-compatible by value (it is not an opaque foreign type, §13.3, because it has storage); foreign code receives it only through `ptr(JmpBuf)`.
 - `setjmp` is a compiler intrinsic, not a callable function: it cannot be named as a function value, passed, or wrapped, because C99 requires the `setjmp` invocation to be in the frame that is jumped back to. It is lowered inline to `setjmp(buf->b)` at the call site. Its result is the value passed to `longjmp`, or 0 on the direct call.
 - `longjmp(buf, val)` with `val == 0` returns 1 at the `setjmp` site, as in C99 7.13.2.1. It is a diverging call (`spec/language.md` §8.2): accepted where any type is expected, and no code after it on the same path is reachable.
  - Every call to either function is allowed only inside `unsafe`.
- A `setjmp` call may appear only in the forms C99 7.13.1.1 allows: the whole controlling expression of `if`, `match`, or `while`, either alone or compared with an integer constant expression by a relational or equality operator, or the operand of `!` in such a position, or an expression statement on its own. Any other use is error E407.
 - **Transparent `unsafe`.** An `unsafe` block whose entire content is a tail `setjmp(...)` call counts as that call, in the alone, comparison and negated forms (`match unsafe { sj.setjmp(^jb) } {... }`, `unsafe { sj.setjmp(^jb) } == 0`); it is lowered bare. A block with anything else (even a declaration) or a nested transparent block is E407.
 - **Binding the result.** A `match` on `setjmp` has only integer-literal arms (or-patterns of literals are allowed) plus a required `default`, and lowers to a C `switch`; a binding pattern, a guard, or a `default` that names the value is E407 (pass data through a field written before `longjmp`). The `if` forms lower to `if`.
- **Locals modified between `setjmp` and `longjmp` (C99 §7.13.2.1p3 & §6.7.3p5).**
  In a function that calls `sj.setjmp`:
 1. Any non-`JmpBuf` local that is directly assigned (including field/index assignment) on a path after `setjmp` and is **not** address-taken or borrowed (`&`/`^`/`ptr`) is lowered with the C `volatile` qualifier. (`JmpBuf` itself is excluded from `volatile`, since C99 `setjmp(jmp_buf)` takes non-`volatile` `jmp_buf`.)
 2. Forming a mutable borrow (`^x`), a raw pointer (`ptr`), or an interior-mutable shared borrow (`&x`) of a local `x` (other than `^jb`/`&jb` for the `setjmp`/`longjmp` calls themselves) in a function that calls `setjmp` is **error E407**. *(Rationale: C99 §7.13.2.1p3 requires `volatile` for automatic objects modified across `longjmp`, while C99 §6.7.3p5 forbids accessing a `volatile` object through a non-`volatile` pointer parameter. Place state mutated by callees across `longjmp` in a struct or value passed by `^T` parameter from the caller.)*
  3. A function that calls `setjmp` may not declare owner locals (`own(T)` or `Drop` types) or contain `defer`, because their drop state would be lost by a jump; violating this is error E407.
- **Validity of the buffer.** `longjmp(buf, v)` is undefined behaviour if `buf` was never filled by `setjmp`, or if the function that called `setjmp` on it has returned, or if the jump would enter a scope that `setjmp` was not in (C99 7.13.2.1p2). The borrow checker does not track this; it is the `unsafe` caller's obligation. A `JmpBuf` stored outside the frame of its `setjmp` (in a struct, global or heap object) is allowed, but using it after that frame returns is the same undefined behaviour.
- **`longjmp` precondition.** `longjmp` is `unsafe` and has a precondition the checker does not track (it is the caller's obligation): the jump **must not leave a `scope` body or a task**, because that would skip the join barrier while the children still reference the frame (`spec/concurrency.md` §3), and it **must not cross a frame with live owners, lock or other guards, or `defer`s**, because their scope-end drops and `defer` blocks (`borrow-checker.md` §10.3) would be bypassed. A violation is undefined behaviour, not a leak; the ordinary-code way to leave such a frame is a `Result` (§1). Jumping into an owned scope, or into a function whose `setjmp` call has returned, is likewise undefined behaviour (same restriction as `goto` in `language.md` §8.6).
- Safe code never uses `setjmp`/`longjmp`.
