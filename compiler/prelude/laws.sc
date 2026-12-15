// SafeC prelude, unit 8 of 9: the trusted list of prelude assumptions
// (rules.md B.9, decision R3-3).
//
// GENERATED FILE - do not edit.  It is written by tools/gen_laws.sh from
// tools/laws.tab, which is the single list: change the table and regenerate.
//
//     sh tools/gen_laws.sh > prelude/laws.sc
//     sh tools/gen_laws.sh | diff - prelude/laws.sc
//
// Everything in the prelude that states a law is here and nowhere else: the
// total requirements Eq and Ord with the laws of generics.md §4, the law lines
// of every Eq and Ord satisfaction the prelude gives (with the mode that
// discharges each), and the B.9 entries on primitive arithmetic.  No other
// prelude file and no compiler table states a law, and adding, removing or
// changing an entry is a change to the trusted base that needs review.
//
// Modes (rules.md B.9, B.2): an entry over at most 2^20 values is by
// test(all()), anything wider is by assume with the spec section that makes it
// true; all() above 2^20 values is an error, so a two-parameter law is tested
// only at 8 bits and a three-parameter one is always assumed.  The 8- and
// 16-bit entries are separate from the wider ones, and the c_* types are always
// assumed because their width is the target's (§13.2).
//
// A line marked BLOCKED is the canonical text of an entry the front end cannot
// parse yet: spec/grammar.md §2.9 makes a law's proposition an expression
// (prop_expr = expr), while rules.md B.1 defines the curried implication
// "(P) -> Q" as a type, so no spelling of it reaches the parser.  The text is
// kept, commented, so that enabling it is a change of one flag in
// tools/laws.tab plus the front-end fix.  A satisfaction lines only the laws
// its requirement has, so a blocked requirement law blocks its lines too.

// ---- the requirements Eq and Ord (generics.md §4, rules.md B.3) ----
pub requirement Eq(T: type) where PartialEq(T) {
    theorem reflexive(a: ref(T)) -> holds(equals(a, a));
    // BLOCKED: theorem symmetric(a: ref(T), b: ref(T)) -> (holds(equals(a, b))) -> holds(equals(b, a));
    // BLOCKED: theorem transitive(a: ref(T), b: ref(T), c: ref(T)) -> (holds(equals(a, b)), holds(equals(b, c))) -> holds(equals(a, c));
}

pub requirement Ord(T: type) where PartialOrd(T), Eq(T) {
    theorem irreflexive(a: ref(T)) -> holds(!lt(a, a));
    // BLOCKED: theorem transitive(a: ref(T), b: ref(T), c: ref(T)) -> (holds(lt(a, b)), holds(lt(b, c))) -> holds(lt(a, c));
    theorem le_total(a: ref(T), b: ref(T)) -> eq(bool, le(a, b), !lt(b, a));
    theorem lt_equals(a: ref(T), b: ref(T)) -> eq(bool, equals(a, b), !lt(a, b) && !lt(b, a));
}

// ---- the primitive Eq and Ord satisfactions (generics.md §4) ----
//
// Every integer type of §13.2, bool and char satisfy Eq; bool has no ordering
// and no Ord (language §7.1, Q191, decision R3-5).  Eq and Ord have no operations
// of their own, only laws, so these satisfactions bind nothing and only line the
// laws; the equals/lt/le bodies they would use are the T_equals, T_lt and T_le
// intrinsics of prelude/ints.sc.  The float types are absent: Eq's reflexive law
// fails for NaN, so f32 and f64 satisfy only the partial requirements
// (prelude/floats.sc, generics.md §4).
// i8
satisfy Eq(i8) {
    theorem reflexive by test(all());
    // BLOCKED: theorem symmetric by test(all());
    // BLOCKED: theorem transitive by assume("§4.1: == on i8 is transitive");
}

satisfy Ord(i8) {
    theorem irreflexive by test(all());
    // BLOCKED: theorem transitive by assume("§4.1: < on i8 is transitive");
    theorem le_total by test(all());
    theorem lt_equals by test(all());
}

// i16
satisfy Eq(i16) {
    theorem reflexive by test(all());
    // BLOCKED: theorem symmetric by assume("§4.1: == on i16 is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1: == on i16 is transitive");
}

satisfy Ord(i16) {
    theorem irreflexive by test(all());
    // BLOCKED: theorem transitive by assume("§4.1: < on i16 is transitive");
    theorem le_total by assume("§4.1: <= on i16 is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1: == on i16 is neither less, Q140");
}

// i32
satisfy Eq(i32) {
    theorem reflexive by assume("§4.1: == on i32 is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1: == on i32 is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1: == on i32 is transitive");
}

satisfy Ord(i32) {
    theorem irreflexive by assume("§4.1: < on i32 is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1: < on i32 is transitive");
    theorem le_total by assume("§4.1: <= on i32 is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1: == on i32 is neither less, Q140");
}

// i64
satisfy Eq(i64) {
    theorem reflexive by assume("§4.1: == on i64 is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1: == on i64 is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1: == on i64 is transitive");
}

satisfy Ord(i64) {
    theorem irreflexive by assume("§4.1: < on i64 is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1: < on i64 is transitive");
    theorem le_total by assume("§4.1: <= on i64 is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1: == on i64 is neither less, Q140");
}

// isize
satisfy Eq(isize) {
    theorem reflexive by assume("§4.1: == on isize is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1: == on isize is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1: == on isize is transitive");
}

satisfy Ord(isize) {
    theorem irreflexive by assume("§4.1: < on isize is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1: < on isize is transitive");
    theorem le_total by assume("§4.1: <= on isize is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1: == on isize is neither less, Q140");
}

// u8
satisfy Eq(u8) {
    theorem reflexive by test(all());
    // BLOCKED: theorem symmetric by test(all());
    // BLOCKED: theorem transitive by assume("§4.1: == on u8 is transitive");
}

satisfy Ord(u8) {
    theorem irreflexive by test(all());
    // BLOCKED: theorem transitive by assume("§4.1: < on u8 is transitive");
    theorem le_total by test(all());
    theorem lt_equals by test(all());
}

// u16
satisfy Eq(u16) {
    theorem reflexive by test(all());
    // BLOCKED: theorem symmetric by assume("§4.1: == on u16 is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1: == on u16 is transitive");
}

satisfy Ord(u16) {
    theorem irreflexive by test(all());
    // BLOCKED: theorem transitive by assume("§4.1: < on u16 is transitive");
    theorem le_total by assume("§4.1: <= on u16 is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1: == on u16 is neither less, Q140");
}

// u32
satisfy Eq(u32) {
    theorem reflexive by assume("§4.1: == on u32 is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1: == on u32 is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1: == on u32 is transitive");
}

satisfy Ord(u32) {
    theorem irreflexive by assume("§4.1: < on u32 is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1: < on u32 is transitive");
    theorem le_total by assume("§4.1: <= on u32 is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1: == on u32 is neither less, Q140");
}

// u64
satisfy Eq(u64) {
    theorem reflexive by assume("§4.1: == on u64 is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1: == on u64 is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1: == on u64 is transitive");
}

satisfy Ord(u64) {
    theorem irreflexive by assume("§4.1: < on u64 is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1: < on u64 is transitive");
    theorem le_total by assume("§4.1: <= on u64 is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1: == on u64 is neither less, Q140");
}

// usize
satisfy Eq(usize) {
    theorem reflexive by assume("§4.1: == on usize is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1: == on usize is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1: == on usize is transitive");
}

satisfy Ord(usize) {
    theorem irreflexive by assume("§4.1: < on usize is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1: < on usize is transitive");
    theorem le_total by assume("§4.1: <= on usize is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1: == on usize is neither less, Q140");
}

// c_char
satisfy Eq(c_char) {
    theorem reflexive by assume("§4.1 and §13.2 at the target width: == on c_char is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1 and §13.2 at the target width: == on c_char is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: == on c_char is transitive");
}

satisfy Ord(c_char) {
    theorem irreflexive by assume("§4.1 and §13.2 at the target width: < on c_char is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: < on c_char is transitive");
    theorem le_total by assume("§4.1 and §13.2 at the target width: <= on c_char is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1 and §13.2 at the target width: == on c_char is neither less, Q140");
}

// c_schar
satisfy Eq(c_schar) {
    theorem reflexive by assume("§4.1 and §13.2 at the target width: == on c_schar is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1 and §13.2 at the target width: == on c_schar is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: == on c_schar is transitive");
}

satisfy Ord(c_schar) {
    theorem irreflexive by assume("§4.1 and §13.2 at the target width: < on c_schar is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: < on c_schar is transitive");
    theorem le_total by assume("§4.1 and §13.2 at the target width: <= on c_schar is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1 and §13.2 at the target width: == on c_schar is neither less, Q140");
}

// c_uchar
satisfy Eq(c_uchar) {
    theorem reflexive by assume("§4.1 and §13.2 at the target width: == on c_uchar is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1 and §13.2 at the target width: == on c_uchar is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: == on c_uchar is transitive");
}

satisfy Ord(c_uchar) {
    theorem irreflexive by assume("§4.1 and §13.2 at the target width: < on c_uchar is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: < on c_uchar is transitive");
    theorem le_total by assume("§4.1 and §13.2 at the target width: <= on c_uchar is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1 and §13.2 at the target width: == on c_uchar is neither less, Q140");
}

// c_short
satisfy Eq(c_short) {
    theorem reflexive by assume("§4.1 and §13.2 at the target width: == on c_short is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1 and §13.2 at the target width: == on c_short is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: == on c_short is transitive");
}

satisfy Ord(c_short) {
    theorem irreflexive by assume("§4.1 and §13.2 at the target width: < on c_short is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: < on c_short is transitive");
    theorem le_total by assume("§4.1 and §13.2 at the target width: <= on c_short is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1 and §13.2 at the target width: == on c_short is neither less, Q140");
}

// c_ushort
satisfy Eq(c_ushort) {
    theorem reflexive by assume("§4.1 and §13.2 at the target width: == on c_ushort is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1 and §13.2 at the target width: == on c_ushort is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: == on c_ushort is transitive");
}

satisfy Ord(c_ushort) {
    theorem irreflexive by assume("§4.1 and §13.2 at the target width: < on c_ushort is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: < on c_ushort is transitive");
    theorem le_total by assume("§4.1 and §13.2 at the target width: <= on c_ushort is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1 and §13.2 at the target width: == on c_ushort is neither less, Q140");
}

// c_int
satisfy Eq(c_int) {
    theorem reflexive by assume("§4.1 and §13.2 at the target width: == on c_int is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1 and §13.2 at the target width: == on c_int is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: == on c_int is transitive");
}

satisfy Ord(c_int) {
    theorem irreflexive by assume("§4.1 and §13.2 at the target width: < on c_int is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: < on c_int is transitive");
    theorem le_total by assume("§4.1 and §13.2 at the target width: <= on c_int is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1 and §13.2 at the target width: == on c_int is neither less, Q140");
}

// c_uint
satisfy Eq(c_uint) {
    theorem reflexive by assume("§4.1 and §13.2 at the target width: == on c_uint is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1 and §13.2 at the target width: == on c_uint is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: == on c_uint is transitive");
}

satisfy Ord(c_uint) {
    theorem irreflexive by assume("§4.1 and §13.2 at the target width: < on c_uint is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: < on c_uint is transitive");
    theorem le_total by assume("§4.1 and §13.2 at the target width: <= on c_uint is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1 and §13.2 at the target width: == on c_uint is neither less, Q140");
}

// c_long
satisfy Eq(c_long) {
    theorem reflexive by assume("§4.1 and §13.2 at the target width: == on c_long is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1 and §13.2 at the target width: == on c_long is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: == on c_long is transitive");
}

satisfy Ord(c_long) {
    theorem irreflexive by assume("§4.1 and §13.2 at the target width: < on c_long is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: < on c_long is transitive");
    theorem le_total by assume("§4.1 and §13.2 at the target width: <= on c_long is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1 and §13.2 at the target width: == on c_long is neither less, Q140");
}

// c_ulong
satisfy Eq(c_ulong) {
    theorem reflexive by assume("§4.1 and §13.2 at the target width: == on c_ulong is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1 and §13.2 at the target width: == on c_ulong is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: == on c_ulong is transitive");
}

satisfy Ord(c_ulong) {
    theorem irreflexive by assume("§4.1 and §13.2 at the target width: < on c_ulong is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: < on c_ulong is transitive");
    theorem le_total by assume("§4.1 and §13.2 at the target width: <= on c_ulong is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1 and §13.2 at the target width: == on c_ulong is neither less, Q140");
}

// c_longlong
satisfy Eq(c_longlong) {
    theorem reflexive by assume("§4.1 and §13.2 at the target width: == on c_longlong is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1 and §13.2 at the target width: == on c_longlong is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: == on c_longlong is transitive");
}

satisfy Ord(c_longlong) {
    theorem irreflexive by assume("§4.1 and §13.2 at the target width: < on c_longlong is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: < on c_longlong is transitive");
    theorem le_total by assume("§4.1 and §13.2 at the target width: <= on c_longlong is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1 and §13.2 at the target width: == on c_longlong is neither less, Q140");
}

// c_ulonglong
satisfy Eq(c_ulonglong) {
    theorem reflexive by assume("§4.1 and §13.2 at the target width: == on c_ulonglong is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1 and §13.2 at the target width: == on c_ulonglong is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: == on c_ulonglong is transitive");
}

satisfy Ord(c_ulonglong) {
    theorem irreflexive by assume("§4.1 and §13.2 at the target width: < on c_ulonglong is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: < on c_ulonglong is transitive");
    theorem le_total by assume("§4.1 and §13.2 at the target width: <= on c_ulonglong is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1 and §13.2 at the target width: == on c_ulonglong is neither less, Q140");
}

// c_ssize
satisfy Eq(c_ssize) {
    theorem reflexive by assume("§4.1 and §13.2 at the target width: == on c_ssize is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1 and §13.2 at the target width: == on c_ssize is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: == on c_ssize is transitive");
}

satisfy Ord(c_ssize) {
    theorem irreflexive by assume("§4.1 and §13.2 at the target width: < on c_ssize is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1 and §13.2 at the target width: < on c_ssize is transitive");
    theorem le_total by assume("§4.1 and §13.2 at the target width: <= on c_ssize is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1 and §13.2 at the target width: == on c_ssize is neither less, Q140");
}

// char
satisfy Eq(char) {
    theorem reflexive by assume("§4.1: == on char is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.1: == on char is symmetric");
    // BLOCKED: theorem transitive by assume("§4.1: == on char is transitive");
}

satisfy Ord(char) {
    theorem irreflexive by assume("§4.1: < on char is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.1: < on char is transitive");
    theorem le_total by assume("§4.1: <= on char is the total order, le(a, b) == !lt(b, a)");
    theorem lt_equals by assume("§4.1: == on char is neither less, Q140");
}

// bool: Eq only.  It has no ordering, so no Ord satisfaction and no
// PartialOrd (language §7.1, Q191, decision R3-5).
satisfy Eq(bool) {
    theorem reflexive by test(all());
    // BLOCKED: theorem symmetric by test(all());
    // BLOCKED: theorem transitive by assume("§7.1: == on bool is transitive");
}

// ---- the generic Eq and Ord satisfactions (generics.md §4, "Content
// equality and order for builtin types") ----
//
// These mirror the PartialEq/PartialOrd satisfactions of prelude/cmp.sc and use
// the same bound functions.  A compound requirement needs the elementwise one in
// its where clause, because a compound PartialOrd is
// where PartialEq(T), PartialOrd(T).  A generic law is never by test: an
// abstract type has no enumerable domain, so every line is by assume.
// str: bytewise, which is code-point order for valid UTF-8 (§4.4).  A bare `str`
// is `str(_)` with the lifetime elided (§4.4), and coherence and dispatch ignore
// lifetimes (rules.md H.2), so the elided form is the spec's str(a).
// BLOCKED(M2-satgen): a satisfaction's own compile-time parameters are not in
// scope for its argument list today (E200: HirDef.as.sat.gen, .ops and .laws
// are never built, which is M2g's HIR payloads).  The canonical text of each
// generic satisfaction follows, commented, and unblocking is the removal of the
// blocked flag in tools/laws.tab once M2g lands.
//
// satisfy Eq(str) {
    // BLOCKED: theorem reflexive by assume("§4.4: bytewise == on a str is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.4: bytewise == on a str is symmetric");
    // BLOCKED: theorem transitive by assume("§4.4: bytewise == on a str is transitive");
// }

// satisfy Ord(str) {
    // BLOCKED: theorem irreflexive by assume("§4.4: bytewise < on a str is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.4: bytewise < on a str is transitive");
    // BLOCKED: theorem le_total by assume("§4.4: bytewise <= on a str is the memcmp order");
    // BLOCKED: theorem lt_equals by assume("§4.4, Q140: bytewise equals is neither less");
// }

// []T, that is slice(_, T)
// satisfy (T: type) Eq([]T) where PartialEq(T) {
    // BLOCKED: theorem reflexive by assume("§4.3: element-wise == on a slice is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.3: element-wise == on a slice is symmetric");
    // BLOCKED: theorem transitive by assume("§4.3: element-wise == on a slice is transitive");
// }

// satisfy (T: type) Ord([]T) where PartialEq(T), PartialOrd(T) {
    // BLOCKED: theorem irreflexive by assume("§4.3: the content order of a slice is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.3: the content order of a slice is transitive");
    // BLOCKED: theorem le_total by assume("§4.3: the first differing index, then the length");
    // BLOCKED: theorem lt_equals by assume("§4.3, Q140: the first unequal index decides both orders");
// }

// [N]T, that is array(T, N)
// satisfy (const n: u64, T: type) Eq([n]T) where PartialEq(T) {
    // BLOCKED: theorem reflexive by assume("§4.3: element-wise == on an array is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.3: element-wise == on an array is symmetric");
    // BLOCKED: theorem transitive by assume("§4.3: element-wise == on an array is transitive");
// }

// satisfy (const n: u64, T: type) Ord([n]T) where PartialEq(T), PartialOrd(T) {
    // BLOCKED: theorem irreflexive by assume("§4.3: the content order of an array is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.3: the content order of an array is transitive");
    // BLOCKED: theorem le_total by assume("§4.3: equal lengths, so the first differing index decides");
    // BLOCKED: theorem lt_equals by assume("§4.3, Q140: the first unequal index decides both orders");
// }

// the 2-tuple
// satisfy (A: type, B: type) Eq((A, B)) where PartialEq(A), PartialEq(B) {
    // BLOCKED: theorem reflexive by assume("§4.3d: element-wise == on a tuple is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.3d: element-wise == on a tuple is symmetric");
    // BLOCKED: theorem transitive by assume("§4.3d: element-wise == on a tuple is transitive");
// }

// satisfy (A: type, B: type) Ord((A, B)) where PartialEq(A), PartialEq(B), PartialOrd(A), PartialOrd(B) {
    // BLOCKED: theorem irreflexive by assume("§4.3d: the content order of a tuple is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.3d: the content order of a tuple is transitive");
    // BLOCKED: theorem le_total by assume("§4.3d: the first differing element decides the order");
    // BLOCKED: theorem lt_equals by assume("§4.3d, Q140: the first unequal element decides both orders");
// }

// the 3-tuple
// satisfy (A: type, B: type, C: type) Eq((A, B, C)) where PartialEq(A), PartialEq(B), PartialEq(C) {
    // BLOCKED: theorem reflexive by assume("§4.3d: element-wise == on a tuple is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.3d: element-wise == on a tuple is symmetric");
    // BLOCKED: theorem transitive by assume("§4.3d: element-wise == on a tuple is transitive");
// }

// satisfy (A: type, B: type, C: type) Ord((A, B, C)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialOrd(A), PartialOrd(B), PartialOrd(C) {
    // BLOCKED: theorem irreflexive by assume("§4.3d: the content order of a tuple is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.3d: the content order of a tuple is transitive");
    // BLOCKED: theorem le_total by assume("§4.3d: the first differing element decides the order");
    // BLOCKED: theorem lt_equals by assume("§4.3d, Q140: the first unequal element decides both orders");
// }

// the 4-tuple
// satisfy (A: type, B: type, C: type, D: type) Eq((A, B, C, D)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D) {
    // BLOCKED: theorem reflexive by assume("§4.3d: element-wise == on a tuple is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.3d: element-wise == on a tuple is symmetric");
    // BLOCKED: theorem transitive by assume("§4.3d: element-wise == on a tuple is transitive");
// }

// satisfy (A: type, B: type, C: type, D: type) Ord((A, B, C, D)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D) {
    // BLOCKED: theorem irreflexive by assume("§4.3d: the content order of a tuple is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.3d: the content order of a tuple is transitive");
    // BLOCKED: theorem le_total by assume("§4.3d: the first differing element decides the order");
    // BLOCKED: theorem lt_equals by assume("§4.3d, Q140: the first unequal element decides both orders");
// }

// the 5-tuple
// satisfy (A: type, B: type, C: type, D: type, E: type) Eq((A, B, C, D, E)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E) {
    // BLOCKED: theorem reflexive by assume("§4.3d: element-wise == on a tuple is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.3d: element-wise == on a tuple is symmetric");
    // BLOCKED: theorem transitive by assume("§4.3d: element-wise == on a tuple is transitive");
// }

// satisfy (A: type, B: type, C: type, D: type, E: type) Ord((A, B, C, D, E)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E) {
    // BLOCKED: theorem irreflexive by assume("§4.3d: the content order of a tuple is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.3d: the content order of a tuple is transitive");
    // BLOCKED: theorem le_total by assume("§4.3d: the first differing element decides the order");
    // BLOCKED: theorem lt_equals by assume("§4.3d, Q140: the first unequal element decides both orders");
// }

// the 6-tuple
// satisfy (A: type, B: type, C: type, D: type, E: type, F: type) Eq((A, B, C, D, E, F)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F) {
    // BLOCKED: theorem reflexive by assume("§4.3d: element-wise == on a tuple is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.3d: element-wise == on a tuple is symmetric");
    // BLOCKED: theorem transitive by assume("§4.3d: element-wise == on a tuple is transitive");
// }

// satisfy (A: type, B: type, C: type, D: type, E: type, F: type) Ord((A, B, C, D, E, F)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E), PartialOrd(F) {
    // BLOCKED: theorem irreflexive by assume("§4.3d: the content order of a tuple is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.3d: the content order of a tuple is transitive");
    // BLOCKED: theorem le_total by assume("§4.3d: the first differing element decides the order");
    // BLOCKED: theorem lt_equals by assume("§4.3d, Q140: the first unequal element decides both orders");
// }

// the 7-tuple
// satisfy (A: type, B: type, C: type, D: type, E: type, F: type, G: type) Eq((A, B, C, D, E, F, G)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialEq(G) {
    // BLOCKED: theorem reflexive by assume("§4.3d: element-wise == on a tuple is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.3d: element-wise == on a tuple is symmetric");
    // BLOCKED: theorem transitive by assume("§4.3d: element-wise == on a tuple is transitive");
// }

// satisfy (A: type, B: type, C: type, D: type, E: type, F: type, G: type) Ord((A, B, C, D, E, F, G)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialEq(G), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E), PartialOrd(F), PartialOrd(G) {
    // BLOCKED: theorem irreflexive by assume("§4.3d: the content order of a tuple is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.3d: the content order of a tuple is transitive");
    // BLOCKED: theorem le_total by assume("§4.3d: the first differing element decides the order");
    // BLOCKED: theorem lt_equals by assume("§4.3d, Q140: the first unequal element decides both orders");
// }

// the 8-tuple
// satisfy (A: type, B: type, C: type, D: type, E: type, F: type, G: type, H: type) Eq((A, B, C, D, E, F, G, H)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialEq(G), PartialEq(H) {
    // BLOCKED: theorem reflexive by assume("§4.3d: element-wise == on a tuple is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.3d: element-wise == on a tuple is symmetric");
    // BLOCKED: theorem transitive by assume("§4.3d: element-wise == on a tuple is transitive");
// }

// satisfy (A: type, B: type, C: type, D: type, E: type, F: type, G: type, H: type) Ord((A, B, C, D, E, F, G, H)) where PartialEq(A), PartialEq(B), PartialEq(C), PartialEq(D), PartialEq(E), PartialEq(F), PartialEq(G), PartialEq(H), PartialOrd(A), PartialOrd(B), PartialOrd(C), PartialOrd(D), PartialOrd(E), PartialOrd(F), PartialOrd(G), PartialOrd(H) {
    // BLOCKED: theorem irreflexive by assume("§4.3d: the content order of a tuple is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.3d: the content order of a tuple is transitive");
    // BLOCKED: theorem le_total by assume("§4.3d: the first differing element decides the order");
    // BLOCKED: theorem lt_equals by assume("§4.3d, Q140: the first unequal element decides both orders");
// }

// Option(T): variant declaration order first (None < Some), then the payload
// satisfy (T: type) Eq(Option(T)) where PartialEq(T) {
    // BLOCKED: theorem reflexive by assume("§4.3c: structural == on Option is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.3c: structural == on Option is symmetric");
    // BLOCKED: theorem transitive by assume("§4.3c: structural == on Option is transitive");
// }

// satisfy (T: type) Ord(Option(T)) where PartialEq(T), PartialOrd(T) {
    // BLOCKED: theorem irreflexive by assume("§4.3c: None < Some and the payload order is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.3c: None < Some and the payload order is transitive");
    // BLOCKED: theorem le_total by assume("§4.3c: variant order then payload makes the order total");
    // BLOCKED: theorem lt_equals by assume("§4.3c, Q140: variant order then payload decides both orders");
// }

// Result(T, E): variant declaration order first (Ok < Err), then the payload
// satisfy (T: type, E: type) Eq(Result(T, E)) where PartialEq(T), PartialEq(E) {
    // BLOCKED: theorem reflexive by assume("§4.3c: structural == on Result is reflexive");
    // BLOCKED: theorem symmetric by assume("§4.3c: structural == on Result is symmetric");
    // BLOCKED: theorem transitive by assume("§4.3c: structural == on Result is transitive");
// }

// satisfy (T: type, E: type) Ord(Result(T, E)) where PartialEq(T), PartialEq(E), PartialOrd(T), PartialOrd(E) {
    // BLOCKED: theorem irreflexive by assume("§4.3c: Ok < Err and the payload order is irreflexive");
    // BLOCKED: theorem transitive by assume("§4.3c: Ok < Err and the payload order is transitive");
    // BLOCKED: theorem le_total by assume("§4.3c: variant order then payload makes the order total");
    // BLOCKED: theorem lt_equals by assume("§4.3c, Q140: variant order then payload decides both orders");
// }

// ---- the B.9 entries on primitive arithmetic (rules.md B.9, decision R5-11) ----
//
// The identities of rules.md B.9 at every integer width: addition of 0 and
// multiplication by 1 on each side, and the commutativity of + and *.  They hold
// because integer arithmetic of §4.1 wraps, so both sides are equal modulo 2^n.
// Negation is deliberately absent: -x traps for MIN of a signed type (§4.1,
// §7.1), so a law -(-x) == x has no value at MIN.  M7 reviews this set (rules.md
// B.9) before adding one.
// i8
// BLOCKED: theorem add_zero_i8(x: i8) -> eq(i8, x + 0, x) by test(all());
// BLOCKED: theorem add_zero_right_i8(x: i8) -> eq(i8, 0 + x, x) by test(all());
// BLOCKED: theorem add_comm_i8(a: i8, b: i8) -> eq(i8, a + b, b + a) by test(all());
// BLOCKED: theorem mul_one_i8(x: i8) -> eq(i8, x * 1, x) by test(all());
// BLOCKED: theorem mul_one_right_i8(x: i8) -> eq(i8, 1 * x, x) by test(all());
// BLOCKED: theorem mul_comm_i8(a: i8, b: i8) -> eq(i8, a * b, b * a) by test(all());

// i16
// BLOCKED: theorem add_zero_i16(x: i16) -> eq(i16, x + 0, x) by test(all());
// BLOCKED: theorem add_zero_right_i16(x: i16) -> eq(i16, 0 + x, x) by test(all());
// BLOCKED: theorem add_comm_i16(a: i16, b: i16) -> eq(i16, a + b, b + a) by assume("§4.1: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_i16(x: i16) -> eq(i16, x * 1, x) by test(all());
// BLOCKED: theorem mul_one_right_i16(x: i16) -> eq(i16, 1 * x, x) by test(all());
// BLOCKED: theorem mul_comm_i16(a: i16, b: i16) -> eq(i16, a * b, b * a) by assume("§4.1: wrap-around multiplication is commutative");

// i32
// BLOCKED: theorem add_zero_i32(x: i32) -> eq(i32, x + 0, x) by assume("§4.1: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_i32(x: i32) -> eq(i32, 0 + x, x) by assume("§4.1: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_i32(a: i32, b: i32) -> eq(i32, a + b, b + a) by assume("§4.1: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_i32(x: i32) -> eq(i32, x * 1, x) by assume("§4.1: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_i32(x: i32) -> eq(i32, 1 * x, x) by assume("§4.1: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_i32(a: i32, b: i32) -> eq(i32, a * b, b * a) by assume("§4.1: wrap-around multiplication is commutative");

// i64
// BLOCKED: theorem add_zero_i64(x: i64) -> eq(i64, x + 0, x) by assume("§4.1: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_i64(x: i64) -> eq(i64, 0 + x, x) by assume("§4.1: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_i64(a: i64, b: i64) -> eq(i64, a + b, b + a) by assume("§4.1: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_i64(x: i64) -> eq(i64, x * 1, x) by assume("§4.1: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_i64(x: i64) -> eq(i64, 1 * x, x) by assume("§4.1: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_i64(a: i64, b: i64) -> eq(i64, a * b, b * a) by assume("§4.1: wrap-around multiplication is commutative");

// isize
// BLOCKED: theorem add_zero_isize(x: isize) -> eq(isize, x + 0, x) by assume("§4.1: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_isize(x: isize) -> eq(isize, 0 + x, x) by assume("§4.1: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_isize(a: isize, b: isize) -> eq(isize, a + b, b + a) by assume("§4.1: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_isize(x: isize) -> eq(isize, x * 1, x) by assume("§4.1: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_isize(x: isize) -> eq(isize, 1 * x, x) by assume("§4.1: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_isize(a: isize, b: isize) -> eq(isize, a * b, b * a) by assume("§4.1: wrap-around multiplication is commutative");

// u8
// BLOCKED: theorem add_zero_u8(x: u8) -> eq(u8, x + 0, x) by test(all());
// BLOCKED: theorem add_zero_right_u8(x: u8) -> eq(u8, 0 + x, x) by test(all());
// BLOCKED: theorem add_comm_u8(a: u8, b: u8) -> eq(u8, a + b, b + a) by test(all());
// BLOCKED: theorem mul_one_u8(x: u8) -> eq(u8, x * 1, x) by test(all());
// BLOCKED: theorem mul_one_right_u8(x: u8) -> eq(u8, 1 * x, x) by test(all());
// BLOCKED: theorem mul_comm_u8(a: u8, b: u8) -> eq(u8, a * b, b * a) by test(all());

// u16
// BLOCKED: theorem add_zero_u16(x: u16) -> eq(u16, x + 0, x) by test(all());
// BLOCKED: theorem add_zero_right_u16(x: u16) -> eq(u16, 0 + x, x) by test(all());
// BLOCKED: theorem add_comm_u16(a: u16, b: u16) -> eq(u16, a + b, b + a) by assume("§4.1: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_u16(x: u16) -> eq(u16, x * 1, x) by test(all());
// BLOCKED: theorem mul_one_right_u16(x: u16) -> eq(u16, 1 * x, x) by test(all());
// BLOCKED: theorem mul_comm_u16(a: u16, b: u16) -> eq(u16, a * b, b * a) by assume("§4.1: wrap-around multiplication is commutative");

// u32
// BLOCKED: theorem add_zero_u32(x: u32) -> eq(u32, x + 0, x) by assume("§4.1: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_u32(x: u32) -> eq(u32, 0 + x, x) by assume("§4.1: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_u32(a: u32, b: u32) -> eq(u32, a + b, b + a) by assume("§4.1: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_u32(x: u32) -> eq(u32, x * 1, x) by assume("§4.1: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_u32(x: u32) -> eq(u32, 1 * x, x) by assume("§4.1: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_u32(a: u32, b: u32) -> eq(u32, a * b, b * a) by assume("§4.1: wrap-around multiplication is commutative");

// u64
// BLOCKED: theorem add_zero_u64(x: u64) -> eq(u64, x + 0, x) by assume("§4.1: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_u64(x: u64) -> eq(u64, 0 + x, x) by assume("§4.1: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_u64(a: u64, b: u64) -> eq(u64, a + b, b + a) by assume("§4.1: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_u64(x: u64) -> eq(u64, x * 1, x) by assume("§4.1: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_u64(x: u64) -> eq(u64, 1 * x, x) by assume("§4.1: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_u64(a: u64, b: u64) -> eq(u64, a * b, b * a) by assume("§4.1: wrap-around multiplication is commutative");

// usize
// BLOCKED: theorem add_zero_usize(x: usize) -> eq(usize, x + 0, x) by assume("§4.1: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_usize(x: usize) -> eq(usize, 0 + x, x) by assume("§4.1: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_usize(a: usize, b: usize) -> eq(usize, a + b, b + a) by assume("§4.1: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_usize(x: usize) -> eq(usize, x * 1, x) by assume("§4.1: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_usize(x: usize) -> eq(usize, 1 * x, x) by assume("§4.1: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_usize(a: usize, b: usize) -> eq(usize, a * b, b * a) by assume("§4.1: wrap-around multiplication is commutative");

// c_char
// BLOCKED: theorem add_zero_c_char(x: c_char) -> eq(c_char, x + 0, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_c_char(x: c_char) -> eq(c_char, 0 + x, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_c_char(a: c_char, b: c_char) -> eq(c_char, a + b, b + a) by assume("§4.1 and §13.2 at the target width: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_c_char(x: c_char) -> eq(c_char, x * 1, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_c_char(x: c_char) -> eq(c_char, 1 * x, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_c_char(a: c_char, b: c_char) -> eq(c_char, a * b, b * a) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication is commutative");

// c_schar
// BLOCKED: theorem add_zero_c_schar(x: c_schar) -> eq(c_schar, x + 0, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_c_schar(x: c_schar) -> eq(c_schar, 0 + x, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_c_schar(a: c_schar, b: c_schar) -> eq(c_schar, a + b, b + a) by assume("§4.1 and §13.2 at the target width: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_c_schar(x: c_schar) -> eq(c_schar, x * 1, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_c_schar(x: c_schar) -> eq(c_schar, 1 * x, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_c_schar(a: c_schar, b: c_schar) -> eq(c_schar, a * b, b * a) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication is commutative");

// c_uchar
// BLOCKED: theorem add_zero_c_uchar(x: c_uchar) -> eq(c_uchar, x + 0, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_c_uchar(x: c_uchar) -> eq(c_uchar, 0 + x, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_c_uchar(a: c_uchar, b: c_uchar) -> eq(c_uchar, a + b, b + a) by assume("§4.1 and §13.2 at the target width: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_c_uchar(x: c_uchar) -> eq(c_uchar, x * 1, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_c_uchar(x: c_uchar) -> eq(c_uchar, 1 * x, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_c_uchar(a: c_uchar, b: c_uchar) -> eq(c_uchar, a * b, b * a) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication is commutative");

// c_short
// BLOCKED: theorem add_zero_c_short(x: c_short) -> eq(c_short, x + 0, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_c_short(x: c_short) -> eq(c_short, 0 + x, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_c_short(a: c_short, b: c_short) -> eq(c_short, a + b, b + a) by assume("§4.1 and §13.2 at the target width: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_c_short(x: c_short) -> eq(c_short, x * 1, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_c_short(x: c_short) -> eq(c_short, 1 * x, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_c_short(a: c_short, b: c_short) -> eq(c_short, a * b, b * a) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication is commutative");

// c_ushort
// BLOCKED: theorem add_zero_c_ushort(x: c_ushort) -> eq(c_ushort, x + 0, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_c_ushort(x: c_ushort) -> eq(c_ushort, 0 + x, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_c_ushort(a: c_ushort, b: c_ushort) -> eq(c_ushort, a + b, b + a) by assume("§4.1 and §13.2 at the target width: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_c_ushort(x: c_ushort) -> eq(c_ushort, x * 1, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_c_ushort(x: c_ushort) -> eq(c_ushort, 1 * x, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_c_ushort(a: c_ushort, b: c_ushort) -> eq(c_ushort, a * b, b * a) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication is commutative");

// c_int
// BLOCKED: theorem add_zero_c_int(x: c_int) -> eq(c_int, x + 0, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_c_int(x: c_int) -> eq(c_int, 0 + x, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_c_int(a: c_int, b: c_int) -> eq(c_int, a + b, b + a) by assume("§4.1 and §13.2 at the target width: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_c_int(x: c_int) -> eq(c_int, x * 1, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_c_int(x: c_int) -> eq(c_int, 1 * x, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_c_int(a: c_int, b: c_int) -> eq(c_int, a * b, b * a) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication is commutative");

// c_uint
// BLOCKED: theorem add_zero_c_uint(x: c_uint) -> eq(c_uint, x + 0, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_c_uint(x: c_uint) -> eq(c_uint, 0 + x, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_c_uint(a: c_uint, b: c_uint) -> eq(c_uint, a + b, b + a) by assume("§4.1 and §13.2 at the target width: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_c_uint(x: c_uint) -> eq(c_uint, x * 1, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_c_uint(x: c_uint) -> eq(c_uint, 1 * x, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_c_uint(a: c_uint, b: c_uint) -> eq(c_uint, a * b, b * a) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication is commutative");

// c_long
// BLOCKED: theorem add_zero_c_long(x: c_long) -> eq(c_long, x + 0, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_c_long(x: c_long) -> eq(c_long, 0 + x, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_c_long(a: c_long, b: c_long) -> eq(c_long, a + b, b + a) by assume("§4.1 and §13.2 at the target width: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_c_long(x: c_long) -> eq(c_long, x * 1, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_c_long(x: c_long) -> eq(c_long, 1 * x, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_c_long(a: c_long, b: c_long) -> eq(c_long, a * b, b * a) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication is commutative");

// c_ulong
// BLOCKED: theorem add_zero_c_ulong(x: c_ulong) -> eq(c_ulong, x + 0, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_c_ulong(x: c_ulong) -> eq(c_ulong, 0 + x, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_c_ulong(a: c_ulong, b: c_ulong) -> eq(c_ulong, a + b, b + a) by assume("§4.1 and §13.2 at the target width: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_c_ulong(x: c_ulong) -> eq(c_ulong, x * 1, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_c_ulong(x: c_ulong) -> eq(c_ulong, 1 * x, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_c_ulong(a: c_ulong, b: c_ulong) -> eq(c_ulong, a * b, b * a) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication is commutative");

// c_longlong
// BLOCKED: theorem add_zero_c_longlong(x: c_longlong) -> eq(c_longlong, x + 0, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_c_longlong(x: c_longlong) -> eq(c_longlong, 0 + x, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_c_longlong(a: c_longlong, b: c_longlong) -> eq(c_longlong, a + b, b + a) by assume("§4.1 and §13.2 at the target width: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_c_longlong(x: c_longlong) -> eq(c_longlong, x * 1, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_c_longlong(x: c_longlong) -> eq(c_longlong, 1 * x, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_c_longlong(a: c_longlong, b: c_longlong) -> eq(c_longlong, a * b, b * a) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication is commutative");

// c_ulonglong
// BLOCKED: theorem add_zero_c_ulonglong(x: c_ulonglong) -> eq(c_ulonglong, x + 0, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_c_ulonglong(x: c_ulonglong) -> eq(c_ulonglong, 0 + x, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_c_ulonglong(a: c_ulonglong, b: c_ulonglong) -> eq(c_ulonglong, a + b, b + a) by assume("§4.1 and §13.2 at the target width: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_c_ulonglong(x: c_ulonglong) -> eq(c_ulonglong, x * 1, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_c_ulonglong(x: c_ulonglong) -> eq(c_ulonglong, 1 * x, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_c_ulonglong(a: c_ulonglong, b: c_ulonglong) -> eq(c_ulonglong, a * b, b * a) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication is commutative");

// c_ssize
// BLOCKED: theorem add_zero_c_ssize(x: c_ssize) -> eq(c_ssize, x + 0, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0");
// BLOCKED: theorem add_zero_right_c_ssize(x: c_ssize) -> eq(c_ssize, 0 + x, x) by assume("§4.1 and §13.2 at the target width: wrap-around addition of 0 on the left");
// BLOCKED: theorem add_comm_c_ssize(a: c_ssize, b: c_ssize) -> eq(c_ssize, a + b, b + a) by assume("§4.1 and §13.2 at the target width: wrap-around addition is commutative");
// BLOCKED: theorem mul_one_c_ssize(x: c_ssize) -> eq(c_ssize, x * 1, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1");
// BLOCKED: theorem mul_one_right_c_ssize(x: c_ssize) -> eq(c_ssize, 1 * x, x) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication by 1 on the left");
// BLOCKED: theorem mul_comm_c_ssize(a: c_ssize, b: c_ssize) -> eq(c_ssize, a * b, b * a) by assume("§4.1 and §13.2 at the target width: wrap-around multiplication is commutative");
