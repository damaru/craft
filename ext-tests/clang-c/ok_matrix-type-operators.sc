// source: refs/rust/src/llvm-project/clang/test/Sema/matrix-type-operators.c
// tags: sema
// review: ok
// c-note: upstream (-fenable-matrix -verify) expects errors for mismatched
// matrix add/sub/mul/div shapes and element types, scalar/matrix and
// pointer operands, matrix*scalar assignment shape mismatches, non-integer
// or out-of-range matrix indices, single subscripts, subscripting a call
// result, address-of-matrix-element, and triple subscripts. SafeC has no
// matrix_type, ptr params/derefs do not lower (char* becomes i32), and
// assigning to a param is E003 (local copies instead), so each matrix type
// becomes a struct with one i32 lane; only well-formed lane arithmetic is
// kept and every expected-error case is dropped. Matrix subscript a[r][c]
// becomes lane0 (bad indices dropped). get_matrix() subscripting becomes a
// local copy. main is added; the C test has none.
struct M5x10 { lane0: i32 }
struct M10x5 { lane0: i32 }
struct M10x10 { lane0: i32 }
struct I10x5 { lane0: i32 }
struct I10x10 { lane0: i32 }

fn get_matrix() -> M5x10 { return M5x10 { lane0: 1 }; }

fn madd(a: M10x10, b: M5x10, c: M10x5) -> i32 {
    var r: M10x10 = a;
    r.lane0 = b.lane0 + c.lane0;
    var rb: M5x10 = b;
    rb.lane0 += c.lane0;
    var rs: M5x10 = b;
    rs.lane0 = 10 + b.lane0;
    return r.lane0 + rb.lane0 + rs.lane0 + a.lane0;
}

fn msub(a: M10x10, b: M5x10, c: M10x5) -> i32 {
    var r: M10x10 = a;
    r.lane0 = b.lane0 - c.lane0;
    var rb: M5x10 = b;
    rb.lane0 -= c.lane0;
    var rs: M5x10 = b;
    rs.lane0 = 10 - b.lane0;
    return r.lane0 + rb.lane0 + rs.lane0 + a.lane0;
}

fn mat_mul_ok(a: M10x10, b: M10x10, c: I10x5, d: I10x10, sf: f32, p: i32) -> i32 {
    var r: M10x10 = a;
    r.lane0 = a.lane0 * b.lane0;
    var ri: I10x10 = d;
    ri.lane0 = c.lane0 * c.lane0;
    var rsc: M10x10 = a;
    rsc.lane0 = a.lane0 * (sf as i32);
    return r.lane0 + ri.lane0 + rsc.lane0 + p;
}

fn mat_div_ok(a: M10x10, b: M10x10, sf: f32) -> i32 {
    var r: M10x10 = a;
    r.lane0 = a.lane0 * (sf as i32);
    var rd: M10x10 = b;
    rd.lane0 = b.lane0 / 2;
    return r.lane0 + rd.lane0;
}

fn minsert(a: M5x10, f: f32) -> i32 {
    var r: M5x10 = a;
    r.lane0 = 0;
    r.lane0 = 10;
    var g: M5x10 = get_matrix();
    g.lane0 = (f as i32);
    return r.lane0 + g.lane0;
}

fn mextract(a: M5x10, f: f32) -> i32 {
    var v: i32 = a.lane0;
    var v2: i32 = 0;
    v2 = a.lane0;
    return v + v2 + (f as i32);
}

fn address_of_element(a: i32) -> i32 { return a; }

fn test_triple_subscript(a: M5x10) -> i32 { return a.lane0; }

fn main() -> i32 {
    var bad: i32 = 0;
    var a10: M10x10 = M10x10 { lane0: 2 };
    var b5x10: M5x10 = M5x10 { lane0: 3 };
    var c10x5: M10x5 = M10x5 { lane0: 4 };
    var ci: I10x5 = I10x5 { lane0: 5 };
    var di: I10x10 = I10x10 { lane0: 6 };
    if (madd(a10, b5x10, c10x5) != 29) { bad += 1; }
    if (msub(a10, b5x10, c10x5) != 7) { bad += 1; }
    if (mat_mul_ok(a10, a10, ci, di, 2.0, 1) != 34) { bad += 1; }
    if (mat_div_ok(a10, a10, 3.0) != 7) { bad += 1; }
    if (minsert(b5x10, 9.0) != 19) { bad += 1; }
    if (mextract(b5x10, 1.0) != 7) { bad += 1; }
    if (address_of_element(5) != 5) { bad += 1; }
    if (test_triple_subscript(b5x10) != 3) { bad += 1; }
    return bad;
}
