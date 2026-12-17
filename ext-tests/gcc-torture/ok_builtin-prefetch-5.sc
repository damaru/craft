// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtin-prefetch-5.c
// tags: portable c89 needs-libc gcc-ext
// c-note: every __builtin_prefetch call is dropped (address expressions
// c-note: only, no side effects in the dropped arguments); the helper
// c-note: functions become empty and main keeps its pointer/index updates
// c-note: to the globals inside unsafe. The pointer global is assigned in
// c-note: main because an item-level initialiser cannot borrow a var global.

extern "C" {
    fn exit(status: c_int) -> void;
}
struct S_s { a: c_short, b: c_short, c: [8]c_char }
var sv: S_s = S_s { a: 0 as c_short, b: 0 as c_short, c: [0, ..] };
var arr: [100]c_char = [0, ..];
var ptrv: ptr c_char = null;
var idx: i32 = 3;
fn arg_ptr(p: ptr c_char) -> void {
}
fn arg_idx(p: ptr c_char, i: i32) -> void {
}
fn glob_ptr() -> void {
}
fn glob_idx() -> void {
}
fn main() -> i32 {
    var p1: ptr c_char = null;
    var p2: ptr c_char = null;
    unsafe {
        ptrv = (&arr[0]) as ptr c_char;
        p1 = (&sv.c[1]) as ptr c_char;
        p2 = ptrv + 3;
    }
    arg_ptr(p1);
    arg_ptr(p2);
    unsafe {
        arg_idx(ptrv, 3);
        arg_idx(ptrv + 1, 2);
    }
    unsafe {
        idx = 3;
    }
    glob_ptr();
    glob_idx();
    unsafe {
        ptrv = ptrv + 1;
        idx = 2;
    }
    glob_ptr();
    glob_idx();
    exit(0);
    return 0;
}
