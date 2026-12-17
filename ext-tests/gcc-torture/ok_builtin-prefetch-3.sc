// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtin-prefetch-3.c
// tags: portable c89 needs-libc gcc-ext
// c-note: every __builtin_prefetch call is dropped: the address expressions
// c-note: have no side effects (global reads and pointer arithmetic only),
// c-note: so the helper functions become empty. volatile (on objects and
// c-note: pointers) and static are dropped. The pointer globals are assigned
// c-note: in main inside unsafe because an item-level initialiser cannot
// c-note: borrow a var global; the next fields are set before any call.

extern "C" {
    fn exit(status: c_int) -> void;
}
struct S_s { a: i32, b: c_short, c: c_short, d: [8]c_char, next: ptr S_s }
var glob_vol_int_arr: [100]i32 = [0, ..];
var glob_vol_int: i32 = 0;
var glob_vol_ptr_int: ptr i32 = null;
var glob_ptr_vol_int: ptr i32 = null;
var glob_vol_ptr_vol_int: ptr i32 = null;
var stat_vol_int_arr: [100]i32 = [0, ..];
var stat_vol_int: i32 = 0;
var stat_vol_ptr_int: ptr i32 = null;
var stat_ptr_vol_int: ptr i32 = null;
var stat_vol_ptr_vol_int: ptr i32 = null;
var strv: S_s = S_s { a: 0, b: 0 as c_short, c: 0 as c_short, d: [0, ..], next: null };
var vol_str: S_s = S_s { a: 0, b: 0 as c_short, c: 0 as c_short, d: [0, ..], next: null };
var vol_ptr_str: ptr S_s = null;
var ptr_vol_str: ptr S_s = null;
var vol_ptr_vol_str: ptr S_s = null;
fn simple_vol_global() -> void {
}
fn simple_vol_file() -> void {
}
fn expr_vol_global() -> void {
}
fn main() -> i32 {
    unsafe {
        glob_vol_ptr_int = (&glob_vol_int_arr[0]) as ptr i32;
        glob_ptr_vol_int = (&glob_vol_int_arr[0]) as ptr i32;
        glob_vol_ptr_vol_int = (&glob_vol_int_arr[0]) as ptr i32;
        stat_vol_ptr_int = (&stat_vol_int_arr[0]) as ptr i32;
        stat_ptr_vol_int = (&stat_vol_int_arr[0]) as ptr i32;
        stat_vol_ptr_vol_int = (&stat_vol_int_arr[0]) as ptr i32;
        vol_ptr_str = (&strv) as ptr S_s;
        ptr_vol_str = (&vol_str) as ptr S_s;
        vol_ptr_vol_str = (&vol_str) as ptr S_s;
        strv.next = (&strv) as ptr S_s;
        vol_str.next = (&strv) as ptr S_s;
    }
    simple_vol_global();
    simple_vol_file();
    expr_vol_global();
    exit(0);
    return 0;
}
