// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991227-1.c
// tags: portable c89 needs-libc
// c-note: the two string literals become c_char arrays (their embedded
// c-note: leading NUL is element 0); 1 + "..." becomes (&arr[1]) as
// c-note: ptr c_char in unsafe; the flag ternary becomes if/else.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn doit(flag: i32) -> ptr c_char {
    var wrong: [8]c_char = [0, 'w' as c_char, 'r' as c_char, 'o' as c_char, 'n' as c_char, 'g' as c_char, '\n' as c_char, 0];
    var right: [8]c_char = [0, 'r' as c_char, 'i' as c_char, 'g' as c_char, 'h' as c_char, 't' as c_char, '\n' as c_char, 0];
    var p: ptr c_char = null;
    unsafe {
        if (flag != 0) {
            p = (&wrong[1]) as ptr c_char;
        } else {
            p = (&right[1]) as ptr c_char;
        }
    }
    return p;
}
fn main() -> i32 {
    var result: ptr c_char = doit(0);
    var first: c_char = 0;
    var second: c_char = 0;
    unsafe {
        first = *result;
        second = result[1];
    }
    if (first == ('r' as c_char) && second == ('i' as c_char)) {
        exit(0);
    }
    abort();
    return 0;
}
