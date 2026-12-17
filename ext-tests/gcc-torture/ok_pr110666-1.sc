// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr110666-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the token-pasting macros are concretized: the 12 outer/inner
// c-note: (eq/ne) combinations at constants 0/1/2 and their _v variants are
// c-note: written out as plain functions; volatile parameters are dropped
// c-note: (the _v bodies are identical); noipa dropped.
extern "C" {
    fn abort() -> void;
}
fn eqeq_0(a: i32) -> i32 {
    var ib: i32 = (a == 0) as i32;
    return ((ib == a) as i32);
}
fn eqeq_0_v(a: i32) -> i32 {
    var ib: i32 = (a == 0) as i32;
    return ((ib == a) as i32);
}
fn eqeq_1(a: i32) -> i32 {
    var ib: i32 = (a == 1) as i32;
    return ((ib == a) as i32);
}
fn eqeq_1_v(a: i32) -> i32 {
    var ib: i32 = (a == 1) as i32;
    return ((ib == a) as i32);
}
fn eqeq_2(a: i32) -> i32 {
    var ib: i32 = (a == 2) as i32;
    return ((ib == a) as i32);
}
fn eqeq_2_v(a: i32) -> i32 {
    var ib: i32 = (a == 2) as i32;
    return ((ib == a) as i32);
}
fn eqne_0(a: i32) -> i32 {
    var ib: i32 = (a != 0) as i32;
    return ((ib == a) as i32);
}
fn eqne_0_v(a: i32) -> i32 {
    var ib: i32 = (a != 0) as i32;
    return ((ib == a) as i32);
}
fn eqne_1(a: i32) -> i32 {
    var ib: i32 = (a != 1) as i32;
    return ((ib == a) as i32);
}
fn eqne_1_v(a: i32) -> i32 {
    var ib: i32 = (a != 1) as i32;
    return ((ib == a) as i32);
}
fn eqne_2(a: i32) -> i32 {
    var ib: i32 = (a != 2) as i32;
    return ((ib == a) as i32);
}
fn eqne_2_v(a: i32) -> i32 {
    var ib: i32 = (a != 2) as i32;
    return ((ib == a) as i32);
}
fn neeq_0(a: i32) -> i32 {
    var ib: i32 = (a == 0) as i32;
    return ((ib != a) as i32);
}
fn neeq_0_v(a: i32) -> i32 {
    var ib: i32 = (a == 0) as i32;
    return ((ib != a) as i32);
}
fn neeq_1(a: i32) -> i32 {
    var ib: i32 = (a == 1) as i32;
    return ((ib != a) as i32);
}
fn neeq_1_v(a: i32) -> i32 {
    var ib: i32 = (a == 1) as i32;
    return ((ib != a) as i32);
}
fn neeq_2(a: i32) -> i32 {
    var ib: i32 = (a == 2) as i32;
    return ((ib != a) as i32);
}
fn neeq_2_v(a: i32) -> i32 {
    var ib: i32 = (a == 2) as i32;
    return ((ib != a) as i32);
}
fn nene_0(a: i32) -> i32 {
    var ib: i32 = (a != 0) as i32;
    return ((ib != a) as i32);
}
fn nene_0_v(a: i32) -> i32 {
    var ib: i32 = (a != 0) as i32;
    return ((ib != a) as i32);
}
fn nene_1(a: i32) -> i32 {
    var ib: i32 = (a != 1) as i32;
    return ((ib != a) as i32);
}
fn nene_1_v(a: i32) -> i32 {
    var ib: i32 = (a != 1) as i32;
    return ((ib != a) as i32);
}
fn nene_2(a: i32) -> i32 {
    var ib: i32 = (a != 2) as i32;
    return ((ib != a) as i32);
}
fn nene_2_v(a: i32) -> i32 {
    var ib: i32 = (a != 2) as i32;
    return ((ib != a) as i32);
}
fn main() -> i32 {
    for (var n: i32 = 0 - 1; n <= 2; n += 1) {
        if (eqeq_0_v(n) != eqeq_0(n)) {
            abort();
        }
        if (eqeq_1_v(n) != eqeq_1(n)) {
            abort();
        }
        if (eqeq_2_v(n) != eqeq_2(n)) {
            abort();
        }
        if (eqne_0_v(n) != eqne_0(n)) {
            abort();
        }
        if (eqne_1_v(n) != eqne_1(n)) {
            abort();
        }
        if (eqne_2_v(n) != eqne_2(n)) {
            abort();
        }
        if (neeq_0_v(n) != neeq_0(n)) {
            abort();
        }
        if (neeq_1_v(n) != neeq_1(n)) {
            abort();
        }
        if (neeq_2_v(n) != neeq_2(n)) {
            abort();
        }
        if (nene_0_v(n) != nene_0(n)) {
            abort();
        }
        if (nene_1_v(n) != nene_1(n)) {
            abort();
        }
        if (nene_2_v(n) != nene_2(n)) {
            abort();
        }
    }
    return 0;
}
