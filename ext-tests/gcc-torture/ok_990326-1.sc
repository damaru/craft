// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990326-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: bit-field structs become plain i32 fields; stores go through
// c-note: u14/s14 (14-bit) and u4/s4 (4-bit) helpers replicating C
// c-note: bit-field truncation and sign extension, since the fields are
// c-note: only read as integers here (no layout or sizeof test).
// c-note: __attribute__((aligned)) is dropped; struct tags a-f and
// c-note: gx/gy/hx/hy are renamed Sa-Sf and Sgx/Shx etc.; the plain
// c-note: char/short fields stay c_char/c_short and are read as i32.
struct Sa {
    a: c_char,
    b: c_char,
    c: c_short,
}
struct Sb {
    c: i32,
    b: c_short,
    a: c_short,
}
struct Sc {
    c: i32,
    b: i32,
    a: i32,
}
struct Sd {
    a: i32,
    b: i32,
    c: i32,
}
struct Se {
    c: i32,
    b: i32,
    a: i32,
}
struct Sf {
    a: i32,
    b: i32,
    c: i32,
}
struct Sgx {
    c: i32,
    b: i32,
    a: i32,
}
struct Sgy {
    b: i32,
    a: i32,
    c: i32,
}
struct Shx {
    a: i32,
    b: i32,
    c: i32,
}
struct Shy {
    c: i32,
    a: i32,
    b: i32,
}
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn u14(v: i32) -> i32 {
    return v & 16383;
}
fn s14(v: i32) -> i32 {
    var t: i32 = v & 16383;
    if (t >= 8192) {
        t -= 16384;
    }
    return t;
}
fn u4(v: i32) -> i32 {
    return v & 15;
}
fn s4(v: i32) -> i32 {
    var t: i32 = v & 15;
    if (t >= 8) {
        t -= 16;
    }
    return t;
}
fn a1() -> i32 {
    var x: Sa = Sa { a: (1 as c_char), b: (2 as c_char), c: (~1 as c_short) };
    var y: Sa = Sa { a: (65 as c_char), b: (2 as c_char), c: (~2 as c_short) };
    if ((x.a as i32) == ((y.a as i32) & ~64) && (x.b as i32) == (y.b as i32)) {
        return 1;
    }
    return 0;
}
fn a2() -> i32 {
    var x: Sa = Sa { a: (1 as c_char), b: (66 as c_char), c: (~1 as c_short) };
    var y: Sa = Sa { a: (1 as c_char), b: (2 as c_char), c: (~2 as c_short) };
    if ((x.a as i32) == (y.a as i32) && ((x.b as i32) & ~64) == (y.b as i32)) {
        return 1;
    }
    return 0;
}
fn a3() -> i32 {
    var x: Sa = Sa { a: (9 as c_char), b: (66 as c_char), c: (~1 as c_short) };
    var y: Sa = Sa { a: (33 as c_char), b: (18 as c_char), c: (~2 as c_short) };
    if (((x.a as i32) & ~8) == ((y.a as i32) & ~32) && ((x.b as i32) & ~64) == ((y.b as i32) & ~16)) {
        return 1;
    }
    return 0;
}
fn b1() -> i32 {
    var x: Sb = Sb { c: ~1, b: (2 as c_short), a: (1 as c_short) };
    var y: Sb = Sb { c: ~2, b: (2 as c_short), a: (65 as c_short) };
    if ((x.a as i32) == ((y.a as i32) & ~64) && (x.b as i32) == (y.b as i32)) {
        return 1;
    }
    return 0;
}
fn b2() -> i32 {
    var x: Sb = Sb { c: ~1, b: (66 as c_short), a: (1 as c_short) };
    var y: Sb = Sb { c: ~2, b: (2 as c_short), a: (1 as c_short) };
    if ((x.a as i32) == (y.a as i32) && ((x.b as i32) & ~64) == (y.b as i32)) {
        return 1;
    }
    return 0;
}
fn b3() -> i32 {
    var x: Sb = Sb { c: ~1, b: (66 as c_short), a: (9 as c_short) };
    var y: Sb = Sb { c: ~2, b: (18 as c_short), a: (33 as c_short) };
    if (((x.a as i32) & ~8) == ((y.a as i32) & ~32) && ((x.b as i32) & ~64) == ((y.b as i32) & ~16)) {
        return 1;
    }
    return 0;
}
fn c1() -> i32 {
    var x: Sc = Sc { c: u4(~1), b: u14(2), a: u14(1) };
    var y: Sc = Sc { c: u4(~2), b: u14(2), a: u14(65) };
    if (x.a == (y.a & ~64) && x.b == y.b) {
        return 1;
    }
    return 0;
}
fn c2() -> i32 {
    var x: Sc = Sc { c: u4(~1), b: u14(66), a: u14(1) };
    var y: Sc = Sc { c: u4(~2), b: u14(2), a: u14(1) };
    if (x.a == y.a && (x.b & ~64) == y.b) {
        return 1;
    }
    return 0;
}
fn c3() -> i32 {
    var x: Sc = Sc { c: u4(~1), b: u14(66), a: u14(9) };
    var y: Sc = Sc { c: u4(~2), b: u14(18), a: u14(33) };
    if ((x.a & ~8) == (y.a & ~32) && (x.b & ~64) == (y.b & ~16)) {
        return 1;
    }
    return 0;
}
fn d1() -> i32 {
    var x: Sd = Sd { a: u14(1), b: u14(2), c: u4(~1) };
    var y: Sd = Sd { a: u14(65), b: u14(2), c: u4(~2) };
    if (x.a == (y.a & ~64) && x.b == y.b) {
        return 1;
    }
    return 0;
}
fn d2() -> i32 {
    var x: Sd = Sd { a: u14(1), b: u14(66), c: u4(~1) };
    var y: Sd = Sd { a: u14(1), b: u14(2), c: u4(~2) };
    if (x.a == y.a && (x.b & ~64) == y.b) {
        return 1;
    }
    return 0;
}
fn d3() -> i32 {
    var x: Sd = Sd { a: u14(9), b: u14(66), c: u4(~1) };
    var y: Sd = Sd { a: u14(33), b: u14(18), c: u4(~2) };
    if ((x.a & ~8) == (y.a & ~32) && (x.b & ~64) == (y.b & ~16)) {
        return 1;
    }
    return 0;
}
fn e1() -> i32 {
    var x: Se = Se { c: s4(~1), b: s14(-2), a: s14(-65) };
    var y: Se = Se { c: s4(~2), b: s14(-2), a: s14(-1) };
    if (x.a == (y.a & ~64) && x.b == y.b) {
        return 1;
    }
    return 0;
}
fn e2() -> i32 {
    var x: Se = Se { c: s4(~1), b: s14(-2), a: s14(-1) };
    var y: Se = Se { c: s4(~2), b: s14(-66), a: s14(-1) };
    if (x.a == y.a && (x.b & ~64) == y.b) {
        return 1;
    }
    return 0;
}
fn e3() -> i32 {
    var x: Se = Se { c: s4(~1), b: s14(-18), a: s14(-33) };
    var y: Se = Se { c: s4(~2), b: s14(-66), a: s14(-9) };
    if ((x.a & ~8) == (y.a & ~32) && (x.b & ~64) == (y.b & ~16)) {
        return 1;
    }
    return 0;
}
fn f1() -> i32 {
    var x: Sf = Sf { a: s14(-65), b: s14(-2), c: s4(~1) };
    var y: Sf = Sf { a: s14(-1), b: s14(-2), c: s4(~2) };
    if (x.a == (y.a & ~64) && x.b == y.b) {
        return 1;
    }
    return 0;
}
fn f2() -> i32 {
    var x: Sf = Sf { a: s14(-1), b: s14(-2), c: s4(~1) };
    var y: Sf = Sf { a: s14(-1), b: s14(-66), c: s4(~2) };
    if (x.a == y.a && (x.b & ~64) == y.b) {
        return 1;
    }
    return 0;
}
fn f3() -> i32 {
    var x: Sf = Sf { a: s14(-33), b: s14(-18), c: s4(~1) };
    var y: Sf = Sf { a: s14(-9), b: s14(-66), c: s4(~2) };
    if ((x.a & ~8) == (y.a & ~32) && (x.b & ~64) == (y.b & ~16)) {
        return 1;
    }
    return 0;
}
fn e4() -> i32 {
    var x: Se = Se { c: s4(-1), b: s14(-1), a: s14(0) };
    if (x.a == 0 && (x.b & 0x2000) != 0) {
        return 1;
    }
    return 0;
}
fn f4() -> i32 {
    var x: Sf = Sf { a: s14(0), b: s14(-1), c: s4(-1) };
    if (x.a == 0 && (x.b & 0x2000) != 0) {
        return 1;
    }
    return 0;
}
fn g1() -> i32 {
    var x: Sgx = Sgx { c: s4(~1), b: s14(-2), a: s14(-65) };
    var y: Sgy = Sgy { b: s14(-2), a: s14(-1), c: s4(~2) };
    if (x.a == (y.a & ~64) && x.b == y.b) {
        return 1;
    }
    return 0;
}
fn g2() -> i32 {
    var x: Sgx = Sgx { c: s4(~1), b: s14(-2), a: s14(-1) };
    var y: Sgy = Sgy { b: s14(-66), a: s14(-1), c: s4(~2) };
    if (x.a == y.a && (x.b & ~64) == y.b) {
        return 1;
    }
    return 0;
}
fn g3() -> i32 {
    var x: Sgx = Sgx { c: s4(~1), b: s14(-18), a: s14(-33) };
    var y: Sgy = Sgy { b: s14(-66), a: s14(-9), c: s4(~2) };
    if ((x.a & ~8) == (y.a & ~32) && (x.b & ~64) == (y.b & ~16)) {
        return 1;
    }
    return 0;
}
fn g4() -> i32 {
    var x: Sgx = Sgx { c: s4(~1), b: s14(0x0020), a: s14(0x0010) };
    var y: Sgy = Sgy { b: s14(0x0200), a: s14(0x0100), c: s4(~2) };
    if ((x.a & 0x00f0) == (y.a & 0x0f00) && (x.b & 0x00f0) == (y.b & 0x0f00)) {
        return 1;
    }
    return 0;
}
fn g5() -> i32 {
    var x: Sgx = Sgx { c: s4(~1), b: s14(0x0200), a: s14(0x0100) };
    var y: Sgy = Sgy { b: s14(0x0020), a: s14(0x0010), c: s4(~2) };
    if ((x.a & 0x0f00) == (y.a & 0x00f0) && (x.b & 0x0f00) == (y.b & 0x00f0)) {
        return 1;
    }
    return 0;
}
fn g6() -> i32 {
    var x: Sgx = Sgx { c: s4(~1), b: s14(0xfe20), a: s14(0xfd10) };
    var y: Sgy = Sgy { b: s14(0xc22f), a: s14(0xc11f), c: s4(~2) };
    if ((x.a & 0x03ff) == (y.a & 0x3ff0) && (x.b & 0x03ff) == (y.b & 0x3ff0)) {
        return 1;
    }
    return 0;
}
fn g7() -> i32 {
    var x: Sgx = Sgx { c: s4(~1), b: s14(0xc22f), a: s14(0xc11f) };
    var y: Sgy = Sgy { b: s14(0xfe20), a: s14(0xfd10), c: s4(~2) };
    if ((x.a & 0x3ff0) == (y.a & 0x03ff) && (x.b & 0x3ff0) == (y.b & 0x03ff)) {
        return 1;
    }
    return 0;
}
fn h1() -> i32 {
    var x: Shx = Shx { a: s14(-65), b: s14(-2), c: s4(~1) };
    var y: Shy = Shy { c: s4(~2), a: s14(-1), b: s14(-2) };
    if (x.a == (y.a & ~64) && x.b == y.b) {
        return 1;
    }
    return 0;
}
fn h2() -> i32 {
    var x: Shx = Shx { a: s14(-1), b: s14(-2), c: s4(~1) };
    var y: Shy = Shy { c: s4(~2), a: s14(-1), b: s14(-66) };
    if (x.a == y.a && (x.b & ~64) == y.b) {
        return 1;
    }
    return 0;
}
fn h3() -> i32 {
    var x: Shx = Shx { a: s14(-33), b: s14(-18), c: s4(~1) };
    var y: Shy = Shy { c: s4(~2), a: s14(-9), b: s14(-66) };
    if ((x.a & ~8) == (y.a & ~32) && (x.b & ~64) == (y.b & ~16)) {
        return 1;
    }
    return 0;
}
fn h4() -> i32 {
    var x: Shx = Shx { a: s14(0x0010), b: s14(0x0020), c: s4(~1) };
    var y: Shy = Shy { c: s4(~2), a: s14(0x0100), b: s14(0x0200) };
    if ((x.a & 0x00f0) == (y.a & 0x0f00) && (x.b & 0x00f0) == (y.b & 0x0f00)) {
        return 1;
    }
    return 0;
}
fn h5() -> i32 {
    var x: Shx = Shx { a: s14(0x0100), b: s14(0x0200), c: s4(~1) };
    var y: Shy = Shy { c: s4(~2), a: s14(0x0010), b: s14(0x0020) };
    if ((x.a & 0x0f00) == (y.a & 0x00f0) && (x.b & 0x0f00) == (y.b & 0x00f0)) {
        return 1;
    }
    return 0;
}
fn h6() -> i32 {
    var x: Shx = Shx { a: s14(0xfd10), b: s14(0xfe20), c: s4(~1) };
    var y: Shy = Shy { c: s4(~2), a: s14(0xc11f), b: s14(0xc22f) };
    if ((x.a & 0x03ff) == (y.a & 0x3ff0) && (x.b & 0x03ff) == (y.b & 0x3ff0)) {
        return 1;
    }
    return 0;
}
fn h7() -> i32 {
    var x: Shx = Shx { a: s14(0xc11f), b: s14(0xc22f), c: s4(~1) };
    var y: Shy = Shy { c: s4(~2), a: s14(0xfd10), b: s14(0xfe20) };
    if ((x.a & 0x3ff0) == (y.a & 0x03ff) && (x.b & 0x3ff0) == (y.b & 0x03ff)) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (a1() == 0) {
        abort();
    }
    if (a2() == 0) {
        abort();
    }
    if (a3() == 0) {
        abort();
    }
    if (b1() == 0) {
        abort();
    }
    if (b2() == 0) {
        abort();
    }
    if (b3() == 0) {
        abort();
    }
    if (c1() == 0) {
        abort();
    }
    if (c2() == 0) {
        abort();
    }
    if (c3() == 0) {
        abort();
    }
    if (d1() == 0) {
        abort();
    }
    if (d2() == 0) {
        abort();
    }
    if (d3() == 0) {
        abort();
    }
    if (e1() == 0) {
        abort();
    }
    if (e2() == 0) {
        abort();
    }
    if (e3() == 0) {
        abort();
    }
    if (e4() == 0) {
        abort();
    }
    if (f1() == 0) {
        abort();
    }
    if (f2() == 0) {
        abort();
    }
    if (f3() == 0) {
        abort();
    }
    if (f4() == 0) {
        abort();
    }
    if (g1() == 0) {
        abort();
    }
    if (g2() == 0) {
        abort();
    }
    if (g3() == 0) {
        abort();
    }
    if (g4() != 0) {
        abort();
    }
    if (g5() != 0) {
        abort();
    }
    if (g6() == 0) {
        abort();
    }
    if (g7() == 0) {
        abort();
    }
    if (h1() == 0) {
        abort();
    }
    if (h2() == 0) {
        abort();
    }
    if (h3() == 0) {
        abort();
    }
    if (h4() != 0) {
        abort();
    }
    if (h5() != 0) {
        abort();
    }
    if (h6() == 0) {
        abort();
    }
    if (h7() == 0) {
        abort();
    }
    exit(0);
    return 0;
}
