// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020107-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the empty inline asm constraint asm("" : "=r"(tmp) : "0"(tmp)) is
// c-note: a no-op optimization barrier and is dropped with -fgnu89-inline;
// c-note: pointer subtraction (foo(buf) - 1 - buf) is computed as a byte
// c-note: difference via ptr-to-usize casts since ptr-ptr subtraction is not
// c-note: defined in SafeC; the != comparison result passed to bar becomes
// c-note: an explicit 0/1 local.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var buf: [10]c_char = [0 as c_char, ..];

fn bar(x: i32) -> void {
    if x == 0 {
        abort();
    }
}

fn foo(tmp: ptr c_char) -> ptr c_char {
    unsafe {
        return tmp + 2;
    }
}

fn main() -> i32 {
    var cond: i32 = 0;
    unsafe {
        var fp: ptr c_char = foo((&buf[0]) as ptr c_char);
        var d: usize = ((fp as usize) - (1 as usize)) - (((&buf[0]) as ptr c_char) as usize);
        if d == (1 as usize) {
            cond = 1;
        }
    }
    bar(cond);
    exit(0);
    return 0;
}
