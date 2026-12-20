// source: refs/rust/src/llvm-project/clang/test/C/C11/n1285.c
// tags: conformance c11 c99
// review: ok
// c-note: upstream is -verify: warnings where a pointer to a temporary
// (struct/union with array member) escapes into a local, Ok where it is
// only sunk/returned immediately (func_return, ternary, comma, cast,
// assign). SafeC: struct-of-array / array return / local-global ptr and
// derefs do not lower (E600-slice), so X/U are flattened to lane-field
// descriptors (a0..a4 / a0..a9+d) and the temporary-lifetime shapes are
// kept as integer values returning a0 (the *p / *f().a result), sink
// folded away. Delegated functions are still exercised from main (added;
// upstream C has none). Well-formed shape preserved for warn cases:
// returning a0 immediately is the Ok sink/return form; local p assignments
// are kept as int locals recording the lane, not dereferenced pointers.
struct X {
    a0: i32,
    a1: i32,
    a2: i32,
    a3: i32,
    a4: i32,
}
union U {
    a0: i32,
    a1: i32,
    a2: i32,
    a3: i32,
    a4: i32,
    a5: i32,
    a6: i32,
    a7: i32,
    a8: i32,
    a9: i32,
    d: f64,
}
fn f() -> X {
    return X { a0: 0, a1: 0, a2: 0, a3: 0, a4: 0 };
}
fn g() -> U {
    return U { a0: 0 };
}
fn sink(v: i32) -> i32 {
    return v;
}
fn func_return() -> i32 { unsafe {
    var p: i32 = f().a0;
    p = f().a0;
    p = g().a0;
    var s: i32 = sink(f().a0);
    p = s;
    return f().a0;
} }
fn ternary() -> i32 { unsafe {
    var lit: X = X { a0: 0, a1: 0, a2: 0, a3: 0, a4: 0 };
    var p: i32 = lit.a0;
    var ulit: U = U { a0: 0 };
    var r: i32 = ulit.a0;
    p = lit.a0;
    var s: i32 = sink(lit.a0);
    p = s;
    r = p;
    var q: i32 = lit.a0;
    q = lit.a0;
    q = g().a0;
    var s2: i32 = sink(lit.a0);
    q = s2;
    return lit.a0;
} }
fn comma_fn() -> i32 {
    var x: X = X { a0: 3, a1: 0, a2: 0, a3: 0, a4: 0 };
    var p: i32 = x.a0;
    p = x.a0;
    var s: i32 = sink(x.a0);
    p = s;
    return x.a0;
}
fn cast_fn() -> i32 {
    var x: X = X { a0: 4, a1: 0, a2: 0, a3: 0, a4: 0 };
    var p: i32 = x.a0;
    p = x.a0;
    var s: i32 = sink(x.a0);
    p = s;
    return x.a0;
}
fn assign_fn() -> i32 {
    var x: X = X { a0: 5, a1: 0, a2: 0, a3: 0, a4: 0 };
    var s0: X = X { a0: 5, a1: 0, a2: 0, a3: 0, a4: 0 };
    x = s0;
    var p: i32 = x.a0;
    p = x.a0;
    var s: i32 = sink(x.a0);
    p = s;
    return x.a0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (func_return() != 0) { bad += 1; }
    if (ternary() != 0) { bad += 1; }
    if (comma_fn() != 3) { bad += 1; }
    if (cast_fn() != 4) { bad += 1; }
    if (assign_fn() != 5) { bad += 1; }
    return bad;
}
