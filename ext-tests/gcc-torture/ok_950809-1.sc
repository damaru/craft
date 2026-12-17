// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950809-1.c
// tags: portable c89 needs-libc
// c-note: Struct tag S becomes S809. Field accesses through x and
// c-note: indexing of the pointer t are (*x).field / t[idx] inside
// c-note: unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct S809 { sp: ptr i32, fc: i32, sc: ptr i32, a: [2]i32 }
fn f(x: ptr S809) -> void {
    unsafe {
        var t: ptr i32 = (*x).sc;
        var t1: i32 = t[0];
        var t2: i32 = t[1];
        var t3: i32 = t[2];
        var a0: i32 = (*x).a[0];
        var a1: i32 = (*x).a[1];
        t[2] = t1;
        t[0] = a1;
        (*x).a[1] = a0;
        (*x).a[0] = t3;
        (*x).fc = t2;
        (*x).sp = t;
    }
}
fn main() -> i32 {
    var s: S809 = S809 { sp: null, fc: 0, sc: null, a: [0, 0] };
    var sc: [3]i32 = [2, 3, 4];
    s.sc = (&sc[0]) as ptr i32;
    s.a[0] = 10;
    s.a[1] = 11;
    f((&s) as ptr S809);
    unsafe {
        var sp: ptr i32 = s.sp;
        if (sp[2] != 2) {
            abort();
        }
    }
    exit(0);
    return 0;
}
