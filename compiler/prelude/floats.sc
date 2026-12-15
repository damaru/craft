// SafeC prelude, unit 5 of 9: the float types (generics.md §4, Q94, Q183).
//
// f32 and f64 satisfy PartialEq, PartialOrd, Add, Sub, Mul and Div.  They
// never satisfy Eq or Ord: Eq's `reflexive` fails for NaN and Ord's
// `le_total` fails for NaN, so generic code that needs a total order
// (`where Ord(T)`) rejects floats with E505, and a float never appears in
// prelude/laws.sc.  They satisfy no Rem either: `%` is defined for integers
// only (language §7.1).  The comparison operators have IEEE semantics
// (language §7.1): `NaN != NaN`, and every ordering with a NaN operand is
// false, which is why `le` is its own operation and not `!(b < a)`.
//
// No law is stated here, and none can be: PartialEq, PartialOrd and the
// arithmetic requirements carry no laws (generics.md §4).
//
// The bound functions take their operands as shared borrows (Q140) and return a
// value with no lifetime, so each names no lifetime parameter of its own; the
// operation signature they must equal is elided on both sides (rules.md B.3,
// B.5, Q154).

// ---- f64 ----

pub fn f64_equals(a: ref(f64), b: ref(f64)) -> bool;
pub fn f64_lt(a: ref(f64), b: ref(f64)) -> bool;
pub fn f64_le(a: ref(f64), b: ref(f64)) -> bool;

satisfy PartialEq(f64) { const equals = f64_equals; }
satisfy PartialOrd(f64) { const lt = f64_lt; const le = f64_le; }

pub fn f64_add(a: ref(f64), b: ref(f64)) -> f64;
pub fn f64_sub(a: ref(f64), b: ref(f64)) -> f64;
pub fn f64_mul(a: ref(f64), b: ref(f64)) -> f64;
pub fn f64_div(a: ref(f64), b: ref(f64)) -> f64;

satisfy Add(f64) { const add = f64_add; }
satisfy Sub(f64) { const sub = f64_sub; }
satisfy Mul(f64) { const mul = f64_mul; }
satisfy Div(f64) { const div = f64_div; }

// ---- f32 ----

pub fn f32_equals(a: ref(f32), b: ref(f32)) -> bool;
pub fn f32_lt(a: ref(f32), b: ref(f32)) -> bool;
pub fn f32_le(a: ref(f32), b: ref(f32)) -> bool;

satisfy PartialEq(f32) { const equals = f32_equals; }
satisfy PartialOrd(f32) { const lt = f32_lt; const le = f32_le; }

pub fn f32_add(a: ref(f32), b: ref(f32)) -> f32;
pub fn f32_sub(a: ref(f32), b: ref(f32)) -> f32;
pub fn f32_mul(a: ref(f32), b: ref(f32)) -> f32;
pub fn f32_div(a: ref(f32), b: ref(f32)) -> f32;

satisfy Add(f32) { const add = f32_add; }
satisfy Sub(f32) { const sub = f32_sub; }
satisfy Mul(f32) { const mul = f32_mul; }
satisfy Div(f32) { const div = f32_div; }

// ---- the float methods (Q94, Q183) ----
//
// BLOCKED(M2-methods): a method name can be declared for one type only today:
// the M2 resolver declares every method of a unit in the unit scope and reports
// E201 for the second `max`.  Q179 needs `u32.checked_add` and `i32.checked_add`
// in one file, and language §13.1/Q181 is explicit that a method or associated
// function is reached through its type and may reuse a name; M4p's finding 2 in
// the report is this gap, and the canonical text follows commented.
//
// The methods are the IEEE 754-2019 maximumNumber/minimumNumber and totalOrder
// predicates that code needing a total order on floats calls, because floats
// never satisfy Ord.  f64.max(a, b) and f64.min(a, b) return the other operand
// when one operand is NaN and NaN when both are, and -0 < +0:
// f64.max(-0.0, +0.0) is +0.0 and f64.min(-0.0, +0.0) is -0.0 in either
// argument order.  total_lt is -NaN < -inf < ... < -0 < +0 < ... < +inf < +NaN.
//
// pub fn f64.max(self: f64, b: f64) -> f64;
// pub fn f64.min(self: f64, b: f64) -> f64;
// pub fn f64.total_lt(self: f64, b: f64) -> bool;
//
// pub fn f32.max(self: f32, b: f32) -> f32;
// pub fn f32.min(self: f32, b: f32) -> f32;
// pub fn f32.total_lt(self: f32, b: f32) -> bool;
