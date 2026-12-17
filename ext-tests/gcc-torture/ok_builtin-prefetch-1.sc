// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtin-prefetch-1.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: every __builtin_prefetch call is dropped: its arguments are
// c-note: compile-time constants or enum values with no side effects, and
// c-note: the macro/enum constants only fed those calls. The helper
// c-note: functions keep their signatures with empty bodies.

extern "C" {
    fn exit(status: c_int) -> void;
}
var arr: [10]i32 = [0, ..];
fn good_const(p: ptr const i32) -> void {
}
fn good_enum(p: ptr const i32) -> void {
}
fn good_expr(p: ptr const i32) -> void {
}
fn good_vararg(p: ptr const i32) -> void {
}
fn main() -> i32 {
    unsafe {
        good_const((&arr[0]) as ptr const i32);
        good_enum((&arr[0]) as ptr const i32);
        good_expr((&arr[0]) as ptr const i32);
        good_vararg((&arr[0]) as ptr const i32);
    }
    exit(0);
    return 0;
}
