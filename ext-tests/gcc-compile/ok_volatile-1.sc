// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/volatile-1.c
// tags: portable c89 gcc-ext
// c-note: volatile on the local exception is dropped (no SafeC
// c-note: volatile). exceptions_state_mc_init and foo are implicit
// c-note: declarations in C; declared extern "C". gdberrmsg is
// c-note: unused, as in C.
struct gdb_exception {
    reason: i32
}
extern "C" {
    fn exceptions_state_mc_init(p: ptr gdb_exception) -> i32;
    fn foo() -> i32;
}
fn catch_exceptions_with_msg(gdberrmsg: ptr i32) -> i32 {
    var exception: gdb_exception = gdb_exception { reason: 0 };
    exceptions_state_mc_init((&exception) as ptr gdb_exception);
    if (exception.reason != 0) {
        foo();
    }
    return exception.reason;
}
