// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960312-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the empty inline asm statement asm("" :::) has no effect
// c-note: and is dropped. Pointer field accesses and pointer
// c-note: indexing in f are inside unsafe; the sp check in main
// c-note: reads the pointer field and indexes it in unsafe.
struct S { sp: ptr i32, fc: i32, sc: ptr i32, a: [2]i32 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: ptr S) -> void {
    unsafe {
        var t: ptr i32 = (*x).sc;
        var t1: i32 = t[(0 as usize)];
        var t2: i32 = t[(1 as usize)];
        var t3: i32 = t[(2 as usize)];
        var a0: i32 = (*x).a[(0 as usize)];
        var a1: i32 = (*x).a[(1 as usize)];
        t[(2 as usize)] = t1;
        t[(0 as usize)] = a1;
        (*x).a[(1 as usize)] = a0;
        (*x).a[(0 as usize)] = t3;
        (*x).fc = t2;
        (*x).sp = t;
    }
}
fn main() -> i32 {
    var s: S = S { sp: null, fc: 0, sc: null, a: [0, 0] };
    var sc_arr: [3]i32 = [2, 3, 4];
    var v: i32 = 0;
    s.sc = (&sc_arr[0]) as ptr i32;
    s.a[(0 as usize)] = 10;
    s.a[(1 as usize)] = 11;
    f((&s) as ptr S);
    unsafe {
        var p: ptr i32 = s.sp;
        v = p[(2 as usize)];
    }
    if (v != 2) {
        abort();
    }
    exit(0);
    return 0;
}
