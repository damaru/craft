// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-5.c
// tags: portable c89 needs-libc
// c-note: ap is defined before testit (the C forward declaration is
// c-note: dropped); the static globals t/a are var globals accessed
// c-note: inside unsafe; a[t++] = i is sequenced (store at the old t,
// c-note: then t += 1).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var t: i32 = 0;
var a: [4]i32 = [0, ..];
fn ap(i: i32) -> i32 {
    var tv: i32 = 0;
    unsafe {
        tv = t;
    }
    if (tv > 3) {
        abort();
    }
    unsafe {
        a[tv] = i;
        t = tv + 1;
    }
    return 1;
}
fn testit() -> void {
    var ir: [4]i32 = [0, 1, 2, 3];
    var n: i32 = 1;
    var m: i32 = 3;
    for (var ix: i32 = 1; ix <= 4; ix += 1) {
        if (n == 1) {
            m = 4;
        } else {
            m = n - 1;
        }
        ap(ir[n - 1]);
        n = m;
    }
}
fn main() -> i32 {
    testit();
    var v0: i32 = 0;
    var v1: i32 = 0;
    var v2: i32 = 0;
    var v3: i32 = 0;
    unsafe {
        v0 = a[0];
        v1 = a[1];
        v2 = a[2];
        v3 = a[3];
    }
    if (v0 != 0) {
        abort();
    }
    if (v1 != 3) {
        abort();
    }
    if (v2 != 2) {
        abort();
    }
    if (v3 != 1) {
        abort();
    }
    exit(0);
    return 0;
}
