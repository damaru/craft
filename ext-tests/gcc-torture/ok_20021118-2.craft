// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021118-2.c
// tags: portable c89 needs-libc
// c-note: t1/t2 fall off the end of C non-void functions whose results are
// c-note: never used; return 0 is added. Pointer indexing is inside unsafe.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn t1(f: ptr f32, i: i32, fp1: (f64) -> void, fp2: (f32, f32) -> void) -> i32 {
    fp1(3.0 as f64);
    unsafe {
        f[i] = f[i + 1];
    }
    fp2(2.5 as f32, 3.5 as f32);
    return 0;
}
fn t2(f: ptr f32, i: i32, fp1: (f64) -> void, fp2: (f32, f32) -> void, fp3: (f32) -> void) -> i32 {
    fp3(6.0 as f32);
    fp1(3.0 as f64);
    unsafe {
        f[i] = f[i + 1];
    }
    fp2(2.5 as f32, 3.5 as f32);
    return 0;
}
fn f1(d: f64) -> void {
    if (d != (3.0 as f64)) {
        abort();
    }
}
fn f2(a: f32, b: f32) -> void {
    if (a != (2.5 as f32) || b != (3.5 as f32)) {
        abort();
    }
}
fn f3(a: f32) -> void {
    if (a != (6.0 as f32)) {
        abort();
    }
}
fn main() -> i32 {
    var f: [3]f32 = [2.0 as f32, 3.0 as f32, 4.0 as f32];
    t1((&f[0]) as ptr f32, 0, f1, f2);
    t2((&f[0]) as ptr f32, 1, f1, f2, f3);
    if (f[0] != (3.0 as f32) && f[1] != (4.0 as f32)) {
        abort();
    }
    exit(0);
    return 0;
}
