// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001111-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_abort/__builtin_exit are rewritten to abort/exit. bar's
// c-note: prototype is dropped by defining bar before foo. Reads of var
// c-note: globals u and next_buffer, the next_buffer store and the
// c-note: unsigned-to-ptr cast for data are inside unsafe; unused x is kept.
// c-note: mixed int/unsigned arithmetic is written with explicit as casts.
var next_buffer: i32 = 0;
var t: i32 = 1;
var u: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn bar() -> void {
}
fn foo(offset: c_uint) -> c_long {
    var i: c_uint = 0;
    var buffer: c_uint = 0;
    var x: i32 = 0;
    var data: ptr c_char = null;
    unsafe {
        i = u as c_uint;
        if (i != 0) {
            return (i * (0xce2f as c_uint)) as c_long;
        }
        buffer = next_buffer as c_uint;
        data = (buffer * (0xce2f as c_uint)) as ptr c_char;
        for (i = 0; i < 2; i += 1) {
            bar();
        }
        buffer = next_buffer as c_uint;
    }
    return ((buffer * (0xce2f as c_uint)) as c_long) + (offset as c_long);
}
fn main() -> i32 {
    if (foo(3 as c_uint) != (3 as c_long)) {
        abort();
    }
    unsafe {
        next_buffer = 1;
    }
    if (foo(2 as c_uint) != ((0xce2f as c_long) + 2)) {
        abort();
    }
    exit(0);
    return 0;
}
