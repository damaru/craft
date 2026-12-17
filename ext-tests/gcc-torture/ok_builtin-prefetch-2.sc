// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtin-prefetch-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: every __builtin_prefetch call is dropped: the address expressions
// c-note: have no side effects (global reads and pointer arithmetic only),
// c-note: so the helper functions become empty. static is dropped. The
// c-note: pointer globals are assigned in main inside unsafe because an
// c-note: item-level initialiser cannot borrow a var global; str.next is
// c-note: set before any call, as in C.

extern "C" {
    fn exit(status: c_int) -> void;
}
struct S_s { a: i32, b: c_short, c: c_short, d: [8]c_char, next: ptr S_s }
var glob_int_arr: [100]i32 = [0, ..];
var glob_ptr_int: ptr i32 = null;
var glob_int: i32 = 4;
var stat_int_arr: [100]i32 = [0, ..];
var stat_ptr_int: ptr i32 = null;
var stat_int: i32 = 0;
var strv: S_s = S_s { a: 0, b: 0 as c_short, c: 0 as c_short, d: [0, ..], next: null };
var ptr_str: ptr S_s = null;
fn simple_global() -> void {
}
fn simple_file() -> void {
}
fn simple_static_local() -> void {
}
fn simple_local() -> void {
}
fn simple_arg(g: ptr i32, h: ptr i32, i: i32) -> void {
}
fn expr_global() -> void {
}
fn expr_local() -> void {
}
fn main() -> i32 {
    var gp: ptr i32 = null;
    var gi: i32 = 0;
    unsafe {
        glob_ptr_int = (&glob_int_arr[0]) as ptr i32;
        stat_ptr_int = (&stat_int_arr[0]) as ptr i32;
        ptr_str = (&strv) as ptr S_s;
        strv.next = (&strv) as ptr S_s;
        gp = glob_ptr_int;
        gi = glob_int;
    }
    simple_global();
    simple_file();
    simple_static_local();
    simple_local();
    simple_arg(gp, gp, gi);
    expr_global();
    expr_local();
    exit(0);
    return 0;
}
