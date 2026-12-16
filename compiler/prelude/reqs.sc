// SafeC prelude, unit 2 of 9: the requirements that state no law.
//
// A requirement declared here has operations only (language §9.9, rules.md
// B.3).  The total requirements Eq and Ord, whose laws are the trusted
// prelude list of rules.md B.9, are declared in prelude/laws.sc with their
// satisfactions; nothing else in the prelude states a law.
//
// Operation signatures follow rules.md B.3/Q140: comparison and arithmetic
// operands are shared borrows with the lifetime elided independently per
// parameter, so comparing or adding an owner never moves it.  Every elided
// lifetime stays RG_ELIDED in the stored signature; elision itself is the
// borrow checker's (§10.6, M5), not the prelude's.

// ---- Content equality and order, partial (generics.md §4, Q94, Q140) ----
//
// The operators bind to the *partial* requirements, which carry no laws, so
// IEEE floats can satisfy them: `le` is its own operation because for floats
// `a <= b` is not `!(b < a)` when either is NaN.  The operation is `equals`,
// not `eq`: `eq` is the proposition constructor (Q93).
pub requirement PartialEq(T: type) {
    fn equals(a: ref(T), b: ref(T)) -> bool;
}

pub requirement PartialOrd(T: type) {
    fn lt(a: ref(T), b: ref(T)) -> bool;
    fn le(a: ref(T), b: ref(T)) -> bool;
}

// ---- Arithmetic operators (generics.md §4, language §7.1) ----
//
// One requirement per operator, one type parameter, result T; the operands are
// shared borrows like PartialEq's (Q140's borrowed operands apply to every
// operator requirement).  The prelude satisfies them for every primitive
// numeric type: Add..Rem for the integer types of §13.2 (prelude/ints.sc),
// Add..Div for f32 and f64 (prelude/floats.sc; `%` is integer-only, §7.1).
// The bound functions are intrinsic and a concrete operand lowers to the C
// operator inline; the satisfactions make `where Add(T)`-style constraints
// satisfiable at a primitive type and support `typeof(a + b)` (Q199).
pub requirement Add(T: type) {
    fn add(a: ref(T), b: ref(T)) -> T;
}
pub requirement Sub(T: type) {
    fn sub(a: ref(T), b: ref(T)) -> T;
}
pub requirement Mul(T: type) {
    fn mul(a: ref(T), b: ref(T)) -> T;
}
pub requirement Div(T: type) {
    fn div(a: ref(T), b: ref(T)) -> T;
}
pub requirement Rem(T: type) {
    fn rem(a: ref(T), b: ref(T)) -> T;
}

// ---- Indexing (language §7.1, rules.md B.7) ----
//
// The four indexing requirements, verbatim from §7.1.  A type may satisfy any
// subset of them, at most once for a given (T, K); IndexSet.set has no
// requires, and the prelude satisfactions of arrays and slices bounds-check
// the key (§4.3, prelude/index.sc).
pub requirement Index(T: type, K: type, V: type) {
    fn has(self: ref(T), key: K) -> bool;
    fn get(self: ref(T), key: K) -> V requires(has(self, key));
}

pub requirement IndexRef(T: type, K: type, V: type) {
    fn has(self: ref(T), key: K) -> bool;
    fn get_ref(a: lifetime, self: ref(a, T), key: K) -> ref(a, V) requires(has(self, key));
}

pub requirement IndexMut(T: type, K: type, V: type) {
    fn has(self: ref(T), key: K) -> bool;
    fn get_mut(a: lifetime, self: mut(a, T), key: K) -> mut(a, V) requires(has(&self, key));
}

pub requirement IndexSet(T: type, K: type, V: type) {
    fn set(self: mut(T), key: K, value: V);
}

// ---- Range-index views (language §4.3, Q139) ----
//
// A family separate from Index*: `v[lo..hi]` on a library type is
// `T.as_slice(&v)[lo..hi]`.  `E` is `out`: determining on T, and a type may not satisfy both
// AsSlice and AsStr (E506, "range-index view satisfied twice").
pub requirement AsSlice(T: type, out E: type) {
    fn as_slice(a: lifetime, self: ref(a, T)) -> slice(a, E);
}

pub requirement AsSliceMut(T: type, out E: type) where AsSlice(T, E) {
    fn as_slice_mut(a: lifetime, self: mut(a, T)) -> slice_mut(a, E);
}

pub requirement AsStr(T: type) {
    fn as_str(a: lifetime, self: ref(a, T)) -> str(a);
}

// ---- Smart-pointer dereference (language §7.2, Q155) ----
//
// `U` is `out`: determining on T.  The prelude satisfies neither for own(T) or gc(T), so a
// user Deref never overlaps the built-in deref-borrow.
pub requirement Deref(T: type, out U: type) {
    fn deref(a: lifetime, self: ref(a, T)) -> ref(a, U);
}

pub requirement DerefMut(T: type, out U: type) where Deref(T, U) {
    fn deref_mut(a: lifetime, self: mut(a, T)) -> mut(a, U);
}

// ---- Iteration (language §8.5, Q85) ----
// `T`/`I` are `out`: the iterated type determines the item and iterator type.
pub requirement Iterator(I: type, out T: type) {
    fn next(self: mut(I)) -> Option(T);
}

pub requirement IntoIter(C: type, out I: type) {
    fn into_iter(c: C) -> I;
}

// ---- The forwarding Iterator satisfaction (language §8.5, Q185) ----
//
// Headless, in the requirement's unit (rules.md H.3 place 1): `mut(a, I)`
// satisfies Iterator whenever `I` does, by advancing the borrow in place.  So
// `for c in ^it` on a `var` iterator binding iterates `mut(a, I)` and leaves
// `it` where the loop stopped, and `for x in ^v` on a `Vec(T)` falls through to
// IntoIter when this satisfaction's `where` fails, which is the one non-fatal
// where failure in the language (the query of §8.5).
//
// The bound function takes the receiver the substituted signature names:
// `Iterator(mut(a, I), T).next` is `next(self: mut(mut(a, I))) -> Option(T)`,
// and its own `where Iterator(I, T)` is the satisfaction's.  It is not object
// safe and not an intrinsic: `next` of the inner I is reached through the
// requirement, so the body is a wrapper the library plan supplies (its body is
// not part of this declaration-only slice).
pub fn iter_mut_next(I: type, T: type, it: mut(mut(I))) -> Option(T) where Iterator(I, T);

// BLOCKED(M2-satgen): a satisfaction's own compile-time parameters are not yet
// in scope for its argument list (E200: HirDef.as.sat.gen, .ops and .laws are
// never built, which is M2g's HIR payloads; M4b depends on the same batch).  The
// canonical text follows, commented, and is the only change needed once M2g
// lands.  A type parameter of a satisfaction is what rules.md B.5 means by
// "the parameters are universally quantified over the satisfaction" (Q97).

// The elided `mut(I)` is `mut(_, I)` with a fresh lifetime (§4.2), which is
// the spec's `mut(a, I)` with the parameter elided: coherence and dispatch
// ignore lifetimes (rules.md H.2).
//
// satisfy(I: type, T: type) Iterator(mut(I), T) where Iterator(I, T) {
//     const next = iter_mut_next;
// }
