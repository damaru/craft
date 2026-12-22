// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/widechar-3.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __builtin_strlen is rewritten as a plain byte-count loop in
// c-note: f. The wide string L"abcdef" becomes a [7]c_int of code
// c-note: points viewed through a ptr c_char; on little-endian the
// c-note: first byte is 97 and the second (high) byte is 0, so the
// c-note: count is 1, matching the __ORDER_LITTLE_ENDIAN branch.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: ptr c_char) -> i32 {
    var n: i32 = 0;
    var p: ptr c_char = x;
    unsafe {
        while (*p != (0 as c_char)) {
            n += 1;
            p = p + 1;
        }
        return n;
    }
}
fn foo() -> i32 {
    var w: [7]c_int = [97, 98, 99, 100, 101, 102, 0];
    unsafe {
        return f((&w[0]) as ptr c_char);
    }
}
fn main() -> i32 {
    if (foo() != 1) {
        abort();
    }
    exit(0);
    return 0;
}
