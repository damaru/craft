// SafeC prelude, unit 7 of 9: the indexing satisfactions of language §7.1
// (rules.md B.7).
//
// `x[k]` is `Index.get`, `&x[k]` is `IndexRef.get_ref`, `^x[k]` is
// `IndexMut.get_mut` and `x[k] = e` is `IndexSet.set` or
// `*get_mut(^x, k) = e`.  Arrays, slices, slice_mut and str take an integer
// key of any integer type, so every satisfaction carries `where Integer(K)`
// (§4.3, Q179), and the prelude satisfactions bounds-check the key: the
// `requires(has(self, key))` of Index/IndexRef/IndexMut is the run-time check
// of a trap on absence (rules.md B.4).
//
// str and []T satisfy only Index and IndexRef (a str is a shared view and a
// slice cannot be written through); arrays and ^[]T (slice_mut) satisfy all
// four; Index exists only when the element type is Copy, because `get` returns
// V by value (§7.1).  Range indexing `a[i..j]` is not an Index* call: it goes
// through AsSlice, AsSliceMut or AsStr (prelude/reqs.sc, Q139).
//
// The bound functions are intrinsic.  get_ref and get_mut tie the result's
// lifetime to the receiver's, which is the elided operation signature after
// substitution (rules.md B.3, B.5, Q154); has, get and set return a value with
// no lifetime.
//
// Status: every satisfaction here is generic in T, K or n, and a satisfaction's
// own compile-time parameters are not in scope for its argument list in this
// front end, so the whole unit is canonical text commented out below the
// marker (see the M4p report); nothing else changes when it is unblocked.

// BLOCKED(M2-satgen): a satisfaction's own compile-time parameters are not yet
// in scope for its argument list (E200: HirDef.as.sat.gen, .ops and .laws are
// never built, which is M2g's HIR payloads; M4b depends on the same batch).  The
// canonical text follows, commented, and is the only change needed once M2g
// lands.  A type parameter of a satisfaction is what rules.md B.5 means by
// "the parameters are universally quantified over the satisfaction" (Q97).

//
// ---- [N]T, that is array(T, N) (language §4.3) ----
//
// pub fn array_has(const n: u64, T: type, K: type, s: ref([n]T), key: K) -> bool where Integer(K);
// pub fn array_get(const n: u64, T: type, K: type, s: ref([n]T), key: K) -> T where Integer(K), Copy(T);
// pub fn array_get_ref(l: lifetime, const n: u64, T: type, K: type, s: ref(l, [n]T), key: K) -> ref(l, T) where Integer(K);
// pub fn array_get_mut(l: lifetime, const n: u64, T: type, K: type, s: mut(l, [n]T), key: K) -> mut(l, T) where Integer(K);
// pub fn array_set(const n: u64, T: type, K: type, s: mut([n]T), key: K, value: T) where Integer(K);
//
// satisfy(const n: u64, T: type, K: type) Index([n]T, K, T) where Integer(K), Copy(T) {
//     const has = array_has;
//     const get = array_get;
// }
//
// satisfy(const n: u64, T: type, K: type) IndexRef([n]T, K, T) where Integer(K) {
//     const has = array_has;
//     const get_ref = array_get_ref;
// }
//
// satisfy(const n: u64, T: type, K: type) IndexMut([n]T, K, T) where Integer(K) {
//     const has = array_has;
//     const get_mut = array_get_mut;
// }
//
// satisfy(const n: u64, T: type, K: type) IndexSet([n]T, K, T) where Integer(K) {
//     const set = array_set;
// }
//
// ---- slice(a, T), written []T (language §4.3) ----
// //
// A shared view: Index and IndexRef only.
//
// pub fn slice_has(a: lifetime, T: type, K: type, s: ref(slice(a, T)), key: K) -> bool where Integer(K);
// pub fn slice_get(a: lifetime, T: type, K: type, s: ref(slice(a, T)), key: K) -> T where Integer(K), Copy(T);
// pub fn slice_get_ref(l: lifetime, a: lifetime, T: type, K: type, s: ref(l, slice(a, T)), key: K) -> ref(l, T) where Integer(K);
//
// satisfy(a: lifetime, T: type, K: type) Index(slice(a, T), K, T) where Integer(K), Copy(T) {
//     const has = slice_has;
//     const get = slice_get;
// }
//
// satisfy(a: lifetime, T: type, K: type) IndexRef(slice(a, T), K, T) where Integer(K) {
//     const has = slice_has;
//     const get_ref = slice_get_ref;
// }
//
// ---- slice_mut(a, T), written ^[]T (language §4.3) ----
// //
// An exclusive view: all four requirements.
//
// pub fn slice_mut_has(a: lifetime, T: type, K: type, s: ref(slice_mut(a, T)), key: K) -> bool where Integer(K);
// pub fn slice_mut_get(a: lifetime, T: type, K: type, s: ref(slice_mut(a, T)), key: K) -> T where Integer(K), Copy(T);
// pub fn slice_mut_get_ref(l: lifetime, a: lifetime, T: type, K: type, s: ref(l, slice_mut(a, T)), key: K) -> ref(l, T) where Integer(K);
// pub fn slice_mut_get_mut(l: lifetime, a: lifetime, T: type, K: type, s: mut(l, slice_mut(a, T)), key: K) -> mut(l, T) where Integer(K);
// pub fn slice_mut_set(a: lifetime, T: type, K: type, s: mut(slice_mut(a, T)), key: K, value: T) where Integer(K);
//
// satisfy(a: lifetime, T: type, K: type) Index(slice_mut(a, T), K, T) where Integer(K), Copy(T) {
//     const has = slice_mut_has;
//     const get = slice_mut_get;
// }
//
// satisfy(a: lifetime, T: type, K: type) IndexRef(slice_mut(a, T), K, T) where Integer(K) {
//     const has = slice_mut_has;
//     const get_ref = slice_mut_get_ref;
// }
//
// satisfy(a: lifetime, T: type, K: type) IndexMut(slice_mut(a, T), K, T) where Integer(K) {
//     const has = slice_mut_has;
//     const get_mut = slice_mut_get_mut;
// }
//
// satisfy(a: lifetime, T: type, K: type) IndexSet(slice_mut(a, T), K, T) where Integer(K) {
//     const set = slice_mut_set;
// }
//
// ---- str(a) (language §4.4) ----
// //
// A shared view of bytes: Index and IndexRef, element type u8.  u8 is Copy, so
// Index needs no Copy of the element type.
//
// pub fn str_has(a: lifetime, K: type, s: ref(str(a)), key: K) -> bool where Integer(K);
// pub fn str_get(a: lifetime, K: type, s: ref(str(a)), key: K) -> u8 where Integer(K);
// pub fn str_get_ref(l: lifetime, a: lifetime, K: type, s: ref(l, str(a)), key: K) -> ref(l, u8) where Integer(K);
//
// satisfy(a: lifetime, K: type) Index(str(a), K, u8) where Integer(K) {
//     const has = str_has;
//     const get = str_get;
// }
//
// satisfy(a: lifetime, K: type) IndexRef(str(a), K, u8) where Integer(K) {
//     const has = str_has;
//     const get_ref = str_get_ref;
// }
