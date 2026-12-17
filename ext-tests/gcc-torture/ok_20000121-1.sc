// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000121-1.c
// tags: portable c99
// c-note: K&R long long parameter becomes c_longlong; the literal "\n"
// c-note: argument becomes a [2]c_char array because a str does not coerce
// c-note: to ptr c_char.
fn big(u: c_longlong) -> void {
}
fn doit(a: c_uint, b: c_uint, id: ptr c_char) -> void {
    unsafe {
        big((*id) as c_longlong);
    }
    big(a as c_longlong);
    big(b as c_longlong);
}
fn main() -> i32 {
    var nl: [2]c_char = ['\n' as c_char, 0];
    doit(1, 1, (&nl[0]) as ptr c_char);
    return 0;
}
