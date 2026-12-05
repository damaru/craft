# Group C decisions (spec/lib/OPEN-QUESTIONS.md), agreed with the designer session

Working log, 2026-12-05. Group C items are per-module API confirmations (C1–C21) and items deferred out of group B (C22–C30). Most are settled by confirming the recommendation in OPEN-QUESTIONS.md; an item that changes a language document gets an Annex A row from Q181 on, otherwise it is "library only". Entries say "Applied: pending" until written into the spec.

## Accepted as written (designer, 2026-12-05). Applied: pending (library).

C1, C4, C5, C6, C8, C9, C10, C11, C13, C14, C15, C19, and C22–C28 (all deferred; none pulled into v1).
Also accepted inside entries with changes: C3 (except L-vec-8); C7 L-atomic-1, L-atomic-3 and the `lock_nc` caller obligation (document it); C12 L-process-4/5/6/7; C16 (except L-rand-2); C17 L-math-1/2/4/5; C18 (except L-json-3, L-dyn-7); C20 (except L-target-7); C21 (except L-setjmp-5); C30 L-num-1/2/3/4.

## Language rows. Applied: Q181–Q186.

- **Q181 (C3 L-vec-8, clarifies Q86).** E209 forbids prelude names only for unqualified items. Methods and associated functions are reached through their type (`v.swap(i, j)`, `Vec.swap`), so they may reuse prelude names. Q179's primitive methods (`abs`, `max`, `min`) rely on this. `Vec.swap_at` becomes `Vec.swap`.
- **Q182 (C7 L-sync-6, L-sync-5, L-atomic-2; extends Q144, Q132).**
  - **`Condvar` in v1.** bindings.md §2 (ABI 1, before the freeze) gains `sc_cond_t`, `SC_COND_INIT`, `sc_cond_wait(c, m)`, `sc_cond_wait_timeout(c, m, ms)`, `sc_cond_notify_one`, `sc_cond_notify_all` and `sc_cond_destroy`.
    - **Waiting:** `cv.wait(g: MutexGuard(a, T)) -> Result(MutexGuard(a, T), MutexGuard(a, T))`. `Ok` means woken, `Err` means cancelled, and both hand back the guard, re-acquired without cancellation. Spurious wakeups are allowed. `wait_while(g, pred)` and `wait_timeout(g, ms)` are also provided; the latter's wakeup result says whether it timed out.
    - **Notify:** `notify_one` and `notify_all` take `self: ref(Condvar)`.
    - **Mutex binding:** a condvar binds to the first mutex it waits with. Waiting with a different mutex traps.
    - **Under `single`:** a wait that no other task can satisfy traps with the deadlock message.
    - **Type properties:** `Condvar` has `Drop`, so it is not `Zeroable`. `Condvar.new()` is a compiler-known constant constructor (concurrency.md §5.6). `Condvar` is on the interior-mutability list and is `Send` + `Sync`.
  - **`RwLock` policy:** writers have preference, and reads are not reentrant. A nested read can deadlock behind a waiting writer, and under `single` it traps.
    - The `posix` binding must request writer preference explicitly (`PTHREAD_RWLOCK_PREFER_WRITER_NONRECURSIVE_NP`) or build the lock from a mutex and condvars.
    - The `c11` binding builds it from `mtx` and `cnd`.
  - **`atomic.fence(ord)`:** a new ABI 1 operation, `void sc_atomic_fence(int ord)`.
  - **More atomics:** `fetch_min`/`fetch_max` are library CAS loops in v1. Float atomics are in v1 only if they are trivial bit-casts over `Atomic(u32/u64)`, otherwise deferred. Pointer atomics are deferred.
- **Q183 (C17 L-math-3, amends Q136; with the C30 `abs` contract, amends Q179).**
  - **`max`/`min`:** `f32`/`f64` `max`/`min` follow IEEE 754-2019 `maximumNumber`/`minimumNumber`. NaN is ignored when the other operand is a number, and `-0 < +0` (`max(-0.0, +0.0) == +0.0`, `min` gives `-0.0`).
  - **Integer `abs`:** `abs(MIN)` traps. `checked_abs`, `wrapping_abs` and `unsigned_abs` are added; `unsigned_abs` returns the unsigned type and never traps.
- **Q184 (C29, C16 L-rand-2).** `pragma(no_copy)` is an item pragma on a `struct` or `enum` that makes the type not `Copy` even when its fields are. The type is move-only. It does not by itself need a drop, and `Zeroable`/`Send`/`Sync` are unaffected. It is applied to every `std/rand` generator. Iterators stay `Copy`, as documented.
- **Q185 (C29, amends H.4 by one exception).**
  - **Prelude forwarding satisfaction:** `satisfy(a, I, T) Iterator(mut(a, I), T) where Iterator(I, T)`, so `for c in ^it` advances `it` in place.
  - **§8.5 query exception:** the "satisfies `Iterator`" test is a query. A match whose `where` clause fails counts as "not satisfied" and falls through to `IntoIter`; it is not an H.4 E505. This is the only place where a failed `where` is non-fatal.
  - **Notes:** iterator types must not add their own `mut`-forwarding satisfaction (E506 by overlap). Q138's "no blanket `IntoIter(I, I)`" still holds.
- **Q186 (C21 L-setjmp-5, errors.md §5).** `longjmp` gets an `unsafe` precondition. It must not leave a `scope` body or task, since that would skip the join barrier while children reference the frame. It must not cross a frame with live owners, guards or `defer`s. A violation is undefined behaviour.

## Library-only changes. Applied: pending (library).

- **C2 L-fmt-6, float formatting digits are normative.**
  - **Shortest form:** the shortest decimal that round-trips. Among shortest candidates, the one closest to the exact binary value; on an exact tie, the even last digit. This is the Steele–White/Ryu definition; implementations may use Ryu, Grisu-exact or Dragonbox and must agree.
  - **Notation:** fixed for `1e-5 <= |x| < 1e16`, scientific outside.
  - **Spelling:** the exponent is `e` with no `+` and no leading zeros. Integral fixed values keep `.0`. Special values are `-0.0`, `inf`, `-inf` and `NaN`.
  - **Explicit precision:** correctly rounded, ties to even.
  - **JSON:** json.md states its own spelling where JSON differs.
- **C12 L-process-1, dropping a `Child`.** It detaches, and drop never blocks. The OS binding records detached pids and reaps them with `waitpid(pid, WNOHANG)` on every later process-module call and at `Command.spawn`. On Windows, detach closes the handles. Add an `unwaited_child` lint.
- **C18 L-json-3.** `ParseOpts.int_overflow: IntOverflow { Float, Error }`, with `Float` as the default.
- **C18 L-dyn-7 and L-dyn-5.** `Int` versus `Float` compares the exact mathematical values, never `i as f64`. Values of different tags are unequal, except `Int`/`Float`, which compare numerically.
- **C20 L-target-7.** `Arch.Arm` becomes `Arch.Arm32`; `AArch64` is kept.
- **C30, the `parse_f64` contract.**
  - **Rounding:** correctly rounded from the exact decimal value, round-half-to-even.
  - **Overflow:** returns ±inf, not an error.
  - **Underflow:** gradual; subnormals and ±0 are returned correctly rounded, not as an error.
  - **Signed zero:** `-0` parses to `-0.0`.
- **C16 L-rand-2.** Generators are `pragma(no_copy)` (Q184), and `split()` is the fork.
