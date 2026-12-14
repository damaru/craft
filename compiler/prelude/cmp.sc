// SafeC prelude, unit 6 of 9: content equality and order (generics.md §4,
// Q140) for str, slices, arrays, tuples, Option and Result.
//
// These satisfactions are headless: their first argument is a builtin view or
// a prelude enum, so there is no declared type to host them, and they are
// placed in the requirement's unit (rules.md H.3 place 1; all prelude units
// count as one unit, decision R3-3).  They are also why a user
// `satisfy PartialEq([]Point)` is E506: it overlaps these.
//
// PartialEq is element-wise (bytewise for str); for valid UTF-8 a bytewise
// comparison is code-point order.  PartialOrd is the content order: find the
// first index i with `!equals(&a_i, &b_i)` and take lt/le of that element
// pair; if there is none, compare the lengths.  Enums order by variant
// declaration order first (None < Some, Ok < Err) and then by payload.  A
// compound PartialOrd therefore needs PartialEq as well as PartialOrd of the
// elements, and with NaN `[1.0, NaN] < [1.0, NaN]` and `<=` are both false: a
// float slice satisfies these two requirements and never Eq or Ord.
//
// There is no satisfaction for slice_mut: compare `s[..]` (language §4.3,
// Q139).  String and Vec(T) satisfy both requirements in std/str and std/vec by
// delegation, not here.  Eq and Ord for these types state laws, so they are in
// prelude/laws.sc and bind the same functions declared here (rules.md B.9).
//
// Every bound function takes its operands as shared borrows with the lifetimes
// elided independently, which is the requirement operation after elision on
// both sides (rules.md B.3, B.5, Q154).
//
// Status: the str satisfactions load today; the generic ones (slice, array,
// tuple, Option, Result) are canonical text commented out below the marker,
// because a satisfaction's own compile-time parameters are not in scope for its
// argument list in this front end (see the BLOCKED marker and the M4p report).

// ---- str(a): bytewise (language §4.4) ----

pub fn str_equals(s: ref(str), t: ref(str)) -> bool;
pub fn str_lt(s: ref(str), t: ref(str)) -> bool;
pub fn str_le(s: ref(str), t: ref(str)) -> bool;

satisfy PartialEq(str) {
    const equals = str_equals;
}

satisfy PartialOrd(str) {
    const lt = str_lt;
    const le = str_le;
}

// BLOCKED(M2-satgen): a satisfaction's own compile-time parameters are not yet
// in scope for its argument list (E200: HirDef.as.sat.gen, .ops and .laws are
// never built, which is M2g's HIR payloads; M4b depends on the same batch).  The
// canonical text follows, commented, and is the only change needed once M2g
// lands.  A type parameter of a satisfaction is what rules.md B.5 means by
// "the parameters are universally quantified over the satisfaction" (Q97).

//
// ---- slice(a, T) (language §4.3) ----
//
// pub fn slice_equals(T: type, s: ref([]T), t: ref([]T)) -> bool where PartialEq(T);
// pub fn slice_lt(T: type, s: ref([]T), t: ref([]T)) -> bool where PartialEq(T), PartialOrd(T);
// pub fn slice_le(T: type, s: ref([]T), t: ref([]T)) -> bool where PartialEq(T), PartialOrd(T);
//
// satisfy(a: lifetime, T: type) PartialEq(slice(a, T)) where PartialEq(T) {
//     const equals = slice_equals;
// }
//
// satisfy(a: lifetime, T: type) PartialOrd(slice(a, T)) where PartialEq(T), PartialOrd(T) {
//     const lt = slice_lt;
//     const le = slice_le;
// }
//
// ---- [N]T, that is array(T, N) (language §4.3) ----
//
// pub fn array_equals(const n: u64, T: type, s: ref([n]T), t: ref([n]T)) -> bool where PartialEq(T);
// pub fn array_lt(const n: u64, T: type, s: ref([n]T), t: ref([n]T)) -> bool where PartialEq(T), PartialOrd(T);
// pub fn array_le(const n: u64, T: type, s: ref([n]T), t: ref([n]T)) -> bool where PartialEq(T), PartialOrd(T);
//
// satisfy(const n: u64, T: type) PartialEq([n]T) where PartialEq(T) {
//     const equals = array_equals;
// }
//
// satisfy(const n: u64, T: type) PartialOrd([n]T) where PartialEq(T), PartialOrd(T) {
//     const lt = array_lt;
//     const le = array_le;
// }
//
// ---- Tuples, arities 2 to 8 (language §4.3d; Open question 9 fixes 2..8) ----
//
// pub fn tuple2_equals(A: type, B: type, s: ref((A, B)), t: ref((A, B))) -> bool where PartialEq(A), PartialEq(B);
// pub fn tuple2_lt(A: type, B: type, s: ref((A, B)), t: ref((A, B))) -> bool where PartialEq(A), PartialEq(B), PartialOrd(A), PartialOrd(B);
// pub fn tuple2_le(A: type, B: type, s: ref((A, B)), t: ref((A, B))) -> bool where PartialEq(A), PartialEq(B), PartialOrd(A), PartialOrd(B);
//
// satisfy(A: type, B: type) PartialEq((A, B)) where PartialEq(A), PartialEq(B) {
//     const equals = tuple2_equals;
// }
//
// satisfy(A: type, B: type) PartialOrd((A, B)) where PartialEq(A), PartialEq(B), PartialOrd(A), PartialOrd(B) {
//     const lt = tuple2_lt;
//     const le = tuple2_le;
// }
//
// pub fn tuple3_equals(A: type, B: type, C: type, s: ref((A, B, C)), t: ref((A, B, C))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C);
// pub fn tuple3_lt(A: type, B: type, C: type, s: ref((A, B, C)), t: ref((A, B, C))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialOrd(A), PartialOrd(B), PartialOrd(C);
// pub fn tuple3_le(A: type, B: type, C: type, s: ref((A, B, C)), t: ref((A, B, C))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialOrd(A), PartialOrd(B), PartialOrd(C);
//
// satisfy(A: type, B: type, C: type) PartialEq((A, B, C)) where PartialEq(A), PartialEq(B), PartialEq(C) {
//     const equals = tuple3_equals;
// }
//
// satisfy(A: type, B: type, C: type) PartialOrd((A, B, C)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialOrd(A), PartialOrd(B), PartialOrd(C) {
//     const lt = tuple3_lt;
//     const le = tuple3_le;
// }
//
// pub fn tuple4_equals(A: type, B: type, C: type, D: type, s: ref((A, B, C, D)), t: ref((A, B, C, D))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D);
// pub fn tuple4_lt(A: type, B: type, C: type, D: type, s: ref((A, B, C, D)), t: ref((A, B, C, D))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D);
// pub fn tuple4_le(A: type, B: type, C: type, D: type, s: ref((A, B, C, D)), t: ref((A, B, C, D))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D);
//
// satisfy(A: type, B: type, C: type, D: type) PartialEq((A, B, C, D)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D) {
//     const equals = tuple4_equals;
// }
//
// satisfy(A: type, B: type, C: type, D: type) PartialOrd((A, B, C, D)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D) {
//     const lt = tuple4_lt;
//     const le = tuple4_le;
// }
//
// pub fn tuple5_equals(A: type, B: type, C: type, D: type, E: type, s: ref((A, B, C, D, E)), t: ref((A, B, C, D, E))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E);
// pub fn tuple5_lt(A: type, B: type, C: type, D: type, E: type, s: ref((A, B, C, D, E)), t: ref((A, B, C, D, E))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E);
// pub fn tuple5_le(A: type, B: type, C: type, D: type, E: type, s: ref((A, B, C, D, E)), t: ref((A, B, C, D, E))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E);
//
// satisfy(A: type, B: type, C: type, D: type, E: type) PartialEq((A, B, C, D, E)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E) {
//     const equals = tuple5_equals;
// }
//
// satisfy(A: type, B: type, C: type, D: type, E: type) PartialOrd((A, B, C, D, E)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E) {
//     const lt = tuple5_lt;
//     const le = tuple5_le;
// }
//
// pub fn tuple6_equals(A: type, B: type, C: type, D: type, E: type, F: type, s: ref((A, B, C, D, E, F)), t: ref((A, B, C, D, E, F))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F);
// pub fn tuple6_lt(A: type, B: type, C: type, D: type, E: type, F: type, s: ref((A, B, C, D, E, F)), t: ref((A, B, C, D, E, F))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E), PartialOrd(F);
// pub fn tuple6_le(A: type, B: type, C: type, D: type, E: type, F: type, s: ref((A, B, C, D, E, F)), t: ref((A, B, C, D, E, F))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E), PartialOrd(F);
//
// satisfy(A: type, B: type, C: type, D: type, E: type, F: type) PartialEq((A, B, C, D, E, F)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F) {
//     const equals = tuple6_equals;
// }
//
// satisfy(A: type, B: type, C: type, D: type, E: type, F: type) PartialOrd((A, B, C, D, E, F)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E), PartialOrd(F) {
//     const lt = tuple6_lt;
//     const le = tuple6_le;
// }
//
// pub fn tuple7_equals(A: type, B: type, C: type, D: type, E: type, F: type, G: type, s: ref((A, B, C, D, E, F, G)), t: ref((A, B, C, D, E, F, G))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialEq(G);
// pub fn tuple7_lt(A: type, B: type, C: type, D: type, E: type, F: type, G: type, s: ref((A, B, C, D, E, F, G)), t: ref((A, B, C, D, E, F, G))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialEq(G), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E), PartialOrd(F), PartialOrd(G);
// pub fn tuple7_le(A: type, B: type, C: type, D: type, E: type, F: type, G: type, s: ref((A, B, C, D, E, F, G)), t: ref((A, B, C, D, E, F, G))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialEq(G), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E), PartialOrd(F), PartialOrd(G);
//
// satisfy(A: type, B: type, C: type, D: type, E: type, F: type, G: type) PartialEq((A, B, C, D, E, F, G)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialEq(G) {
//     const equals = tuple7_equals;
// }
//
// satisfy(A: type, B: type, C: type, D: type, E: type, F: type, G: type) PartialOrd((A, B, C, D, E, F, G)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialEq(G), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E), PartialOrd(F), PartialOrd(G) {
//     const lt = tuple7_lt;
//     const le = tuple7_le;
// }
//
// pub fn tuple8_equals(A: type, B: type, C: type, D: type, E: type, F: type, G: type, H: type, s: ref((A, B, C, D, E, F, G, H)), t: ref((A, B, C, D, E, F, G, H))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialEq(G), PartialEq(H);
// pub fn tuple8_lt(A: type, B: type, C: type, D: type, E: type, F: type, G: type, H: type, s: ref((A, B, C, D, E, F, G, H)), t: ref((A, B, C, D, E, F, G, H))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialEq(G), PartialEq(H), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E), PartialOrd(F), PartialOrd(G), PartialOrd(H);
// pub fn tuple8_le(A: type, B: type, C: type, D: type, E: type, F: type, G: type, H: type, s: ref((A, B, C, D, E, F, G, H)), t: ref((A, B, C, D, E, F, G, H))) -> bool where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialEq(G), PartialEq(H), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E), PartialOrd(F), PartialOrd(G), PartialOrd(H);
//
// satisfy(A: type, B: type, C: type, D: type, E: type, F: type, G: type, H: type) PartialEq((A, B, C, D, E, F, G, H)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialEq(G), PartialEq(H) {
//     const equals = tuple8_equals;
// }
//
// satisfy(A: type, B: type, C: type, D: type, E: type, F: type, G: type, H: type) PartialOrd((A, B, C, D, E, F, G, H)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialEq(G), PartialEq(H), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E), PartialOrd(F), PartialOrd(G), PartialOrd(H) {
//     const lt = tuple8_lt;
//     const le = tuple8_le;
// }
//
// ---- Option(T) (language §4.3c) ----
//
// pub fn option_equals(T: type, s: ref(Option(T)), t: ref(Option(T))) -> bool where PartialEq(T);
// pub fn option_lt(T: type, s: ref(Option(T)), t: ref(Option(T))) -> bool where PartialEq(T), PartialOrd(T);
// pub fn option_le(T: type, s: ref(Option(T)), t: ref(Option(T))) -> bool where PartialEq(T), PartialOrd(T);
//
// satisfy(T: type) PartialEq(Option(T)) where PartialEq(T) {
//     const equals = option_equals;
// }
//
// satisfy(T: type) PartialOrd(Option(T)) where PartialEq(T), PartialOrd(T) {
//     const lt = option_lt;
//     const le = option_le;
// }
//
// ---- Result(T, E) (language §4.3c) ----
//
// pub fn result_equals(T: type, E: type, s: ref(Result(T, E)), t: ref(Result(T, E))) -> bool where PartialEq(T), PartialEq(E);
// pub fn result_lt(T: type, E: type, s: ref(Result(T, E)), t: ref(Result(T, E))) -> bool where PartialEq(T), PartialEq(E), PartialOrd(T), PartialOrd(E);
// pub fn result_le(T: type, E: type, s: ref(Result(T, E)), t: ref(Result(T, E))) -> bool where PartialEq(T), PartialEq(E), PartialOrd(T), PartialOrd(E);
//
// satisfy(T: type, E: type) PartialEq(Result(T, E)) where PartialEq(T), PartialEq(E) {
//     const equals = result_equals;
// }
//
// satisfy(T: type, E: type) PartialOrd(Result(T, E)) where PartialEq(T), PartialEq(E), PartialOrd(T), PartialOrd(E) {
//     const lt = result_lt;
//     const le = result_le;
// }
