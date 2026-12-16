// SafeC prelude, unit 1 of 9: the core declarations.
//
// prelude/*.sc is real SafeC compiled like any other unit, and it is a
// compiler-provided unit, so a bodiless declaration here is an intrinsic
// declaration with a normative signature (language §3.1, §13.1, Q147;
// rules.md B.9).  Every prelude name is declared in exactly one of the nine
// units, and the union is the prelude scope of every unit (Q86):
//
//   core.sc      Option, Result and their variants, Held, Task, Cancelled,
//                token, the compiler-known requirements (Copy, Zeroable,
//                Integer, Drop, Send, Sync, ErrFrom, AtomicValue), the
//                Option/Result conversions and the compile-time builtins
//   reqs.sc      the requirements without laws, and the headless forwarding
//                Iterator satisfaction (Q185)
//   builtins.sc  every builtin of language §13.1
//   ints.sc      the Q179 integer method table and the primitive
//                PartialEq/PartialOrd satisfactions (generated)
//   floats.sc    the f32/f64 satisfactions and max/min/total_lt
//   cmp.sc       content PartialEq/PartialOrd for str, slices, arrays,
//                tuples, Option and Result
//   index.sc     the Index/IndexRef/IndexMut/IndexSet satisfactions
//   laws.sc      every prelude item that states a law, and the requirements
//                Eq and Ord (rules.md B.9; generated)
//   c99.sc       the C99 library table of language §13.3
//
// A name declared twice is a defect: tests/unit/test_prelude.c diffs the
// union against the §13.1 table and fails on a duplicate.

// ---- Option and Result (language §4.3c, Q78) ----

pub enum Option(T: type) {
    None,
    Some(T),
}

pub enum Result(T: type, E: type) {
    Ok(T),
    Err(E),
}

// The prelude methods of §4.3c: "the only conversions between the two
// types".  Both consume their argument, so `o.ok_or(e)` never copies the
// payload.  Intrinsics, bound by unit and name.
pub fn Option(T: type, E: type).ok_or(self: Option(T), e: E) -> Result(T, E);
pub fn Result(T: type, E: type).ok(self: Result(T, E)) -> Option(T);

// ---- Held (Q205, generics.md §2) ----
//
// The marker for a view whose elements are not a contiguous range.  It has no
// fields and no `where`; the borrow checker treats it as a `mut(a, T)` field,
// so a struct with a Held(a, T) field holds an exclusive right for `a`.  The
// compiler marks it ADF_HELD: not Copy, not Zeroable, no drop (M4 Requirement
// 34, M3's builtin answers).
pub struct Held(a: lifetime, T: type) { }

// ---- Structured concurrency (Q142, language §13.1 "Builtin and prelude
// names") ----
//
// Task(s, R) is an opaque compiler-known struct produced only by
// start/spawn (M9); Cancelled is the unit-like struct a cancelled operation
// returns.  `join` consumes the handle and `cancel` does not; M5 maps both to
// IN_TASK_JOIN/IN_TASK_CANCEL through intrin_by_name.
pub struct Task(s: lifetime, R: type);
pub fn Task(s: lifetime, R: type).join(self: own Task(s, R)) -> Result(R, Cancelled);
pub fn Task(s: lifetime, R: type).cancel(self: ref Task(s, R));

pub struct Cancelled { }

// ---- The compiler-known requirements (language §9.8, generics.md §4) ----
//
// Copy, Zeroable and Integer are answered structurally by the compiler, so
// they have no operation and no law, and user code may not write a
// satisfaction of them (rules.md G.4.0, E506).  Send and Sync are structural
// too (concurrency.md §3): only `unsafe satisfy` adds one.  AtomicValue is the
// marker that lets a type be the payload of an Atomic (spec/lib/atomic.md
// §4); only libsafec satisfies it, in M9.  Hash is declared here because the
// prelude scope is M2's single source of prelude names; std/hash owns its
// operations (Q156, Q175).
pub requirement Copy(T: type) { }
pub requirement Zeroable(T: type) { }
// Plain(T) (ISS-682): the inert value types - Copy, no lifetime or borrow,
// no GC handle, no `Drop`.  A compiler-satisfied structural requirement like
// Copy; it is the exact set of types an untagged union may hold
// (generics.md §3), and `Copy` is its prerequisite.
pub requirement Plain(T: type) where Copy(T) { }
pub requirement Integer(T: type) { }
pub requirement Send(T: type) { }
pub requirement Sync(T: type) { }
pub requirement AtomicValue(T: type) { }

// Drop is the one compiler-known requirement with an operation: its body runs
// at scope exit (language §9.8, Q75).  It is satisfied only in the unit that
// declares the type, and never for a primitive, pointer, borrow or foreign
// type (rules.md H.3).
pub requirement Drop(T: type) {
    fn drop(self: mut(T));
}

// `?` converts an error type through ErrFrom (errors.md §2.2, Q126).
pub requirement ErrFrom(E: type, F: type) {
    fn from_err(f: F) -> E;
}

// ---- Names the compiler table still names (M2's skeleton, kept here) ----
//
// Hash: see above.
pub requirement Hash(T: type) { }

// `token` is the compile-time-only type of §3.5.  `error`, `eval`, `file` and
// `line` are the compile-time builtins of §3.1/§3.5; they are not rows of the
// §13.1 table, so no other prelude unit declares them.
pub struct token;

pub fn error(msg: str) diverges;
pub fn eval(t: token) -> token;
pub fn file() -> str;
pub fn line() -> u32;
