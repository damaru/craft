// source: refs/rust/src/llvm-project/clang/test/Sema/assign.c
// tags: sema
// review: fixed test1 now returns `null` as `ptr void` (builds and runs), and the c-note no longer claims test3's writes were removed
// c-note: upstream expects errors for assignments into const-qualified
// objects: through a const struct pointer (test2: x->a), into const array
// elements (test3: b[4]/b2[4]), and whole-struct assignment where a field is
// const (testI/J1/J2: i1=i2, j1=j2, j.i=i), repeated verbatim for the typedef
// spellings testI_/J1_/J2_, plus nested-through-pointer variants (testK1/K2)
// and incomplete/recursive struct cases that error on the declaration itself
// (L's self-field, M1/M2 and N1/N2 mutual incomplete fields) or on assigning
// an int to a struct deref (testL/testM/testN). SafeC has no const struct
// fields and no incomplete types, so ok_ keeps only well-formed shapes: the
// const-object writes and the incomplete/recursive declarations are dropped
// (they are the expected-errors), I/J/K become plain structs with i32
// fields (const dropped, nested pointer j folded to an i32 handle so no deref
// is needed), L/M1/M2/N1/N2 become plain structs with their cross fields as
// i32 handles, and testI/testJ1/testJ2/testK1/testK2 (both spellings) become
// plain field assignments that check clean; testM/testN keep a plain struct
// assignment (*l = 0 dropped as the incompatible-type error it was).
// test1 (return 0 as void*) becomes returning null as a ptr void. test3's
// const arrays become plain [10]i32 locals and their const writes become
// zero increments. main is added for the run-mode area (the C test
// has none) and calls the surviving functions with zero structs.
struct I {
    a: i32
}

struct J {
    i: I
}

struct K {
    j: i32
}

struct L {
    field: i32
}

struct M1 {
    field: i32
}

struct M2 {
    field: i32
}

struct N1 {
    field: i32
}

struct N2 {
    field: i32
}

fn test1() -> ptr void {
    return null;
}

fn test2() -> i32 {
    var anon: I = I { a: 0 };
    anon.a = 0;
    anon.a = 10;
    return anon.a;
}

fn test3() -> void {
    var b: [10]i32 = [0, ..];
    var b2: [10]i32 = [0, ..];
    b[0] += 0;
    b2[0] += 0;
}

fn test_i(i1: I, i2: I) -> i32 {
    var r: I = i1;
    r = i2;
    return r.a;
}

fn test_j1(j1: J, j2: J) -> i32 {
    var r: J = j1;
    r = j2;
    return r.i.a;
}

fn test_j2(j: J, i2: I) -> i32 {
    var r: J = j;
    r.i = i2;
    return r.i.a;
}

fn test_k1(k: K, j2: J) -> i32 {
    var r: J = j2;
    r.i.a = k.j;
    return r.i.a;
}

fn test_k2(k: K, i2: I) -> i32 {
    var r: J = J { i: i2 };
    r.i = i2;
    r.i.a = k.j;
    return r.i.a;
}

fn test_l() -> i32 {
    var v: L = L { field: 0 };
    return v.field;
}

fn test_m() -> i32 {
    var v: M1 = M1 { field: 0 };
    var w: M1 = v;
    return w.field;
}

fn test_n() -> i32 {
    var v: N1 = N1 { field: 0 };
    var w: N1 = v;
    return w.field;
}
fn main() -> i32 {
    var bad: i32 = 0;
    var i0: I = I { a: 7 };
    var i1v: I = I { a: 7 };
    var j0: J = J { i: i0 };
    var j1v: J = J { i: i1v };
    var k0: K = K { j: 3 };
    if (test1() != null) {
        bad += 1;
    }
    if (test2() != 10) {
        bad += 1;
    }
    test3();
    if (test_i(i0, i1v) != 7) {
        bad += 1;
    }
    if (test_j1(j0, j1v) != 7) {
        bad += 1;
    }
    if (test_j2(j0, i1v) != 7) {
        bad += 1;
    }
    if (test_k1(k0, j1v) != 3) {
        bad += 1;
    }
    if (test_k2(k0, i1v) != 3) {
        bad += 1;
    }
    if (test_l() != 0) {
        bad += 1;
    }
    if (test_m() != 0) {
        bad += 1;
    }
    if (test_n() != 0) {
        bad += 1;
    }
    return bad;
}
