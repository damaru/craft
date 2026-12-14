// source: refs/rust/src/llvm-project/clang/test/Sema/indirect-goto.c
// tags: sema
// review: ok
// c-note: upstream (-verify) has goto *l1_ptr (computed goto via &&l1)
// plus two errors: goto *x where x is struct c (incompatible type) and
// goto *y where y is long long (integer to pointer). SafeC has no goto
// at all (E399; labels/break-label exist but computed goto does not),
// and ptr/deref do not lower (integers used instead). The computed goto
// becomes a match dispatch on an i32 handle l1_ptr (0 = the &&l1 label
// address folded to its 0 handle): arm 0 is the l1 target body, and the
// two error gotos collapse to their well-formed counterparts - passing
// the struct field x.x (i32) and the long long y cast to i32 - as
// dispatch arms that just return, keeping the three-shape structure of
// a(). struct c keeps name Cst with field x: i32, param renamed from the
// C type position. main is added (C has none) and calls a.
struct Cst { x: i32 }

fn a(x: Cst, y: c_longlong) -> i32 {
    var l1_ptr: i32 = 0;
    var r: i32 = 0;
    match (l1_ptr) {
        0 => { r = x.x; }
        1 => { r = x.x; }
        default => { r = y as i32; }
    }
    return r;
}

fn main() -> i32 {
    var s: Cst = Cst { x: 0 };
    var yv: c_longlong = 0;
    if (a(s, yv) != 0) { return 1; }
    return 0;
}
