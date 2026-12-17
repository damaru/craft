// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000609-1.c
// tags: portable c89
// c-note: the string initializer for temp is spelled elementwise with
// c-note: zero fill. return temp[0] != 't' is sequenced as an if.
fn main() -> i32 {
    var temp: [1024]c_char = ['t' as c_char, 'e' as c_char, 'm' as c_char, 'p' as c_char, 'f' as c_char, 'i' as c_char, 'l' as c_char, 'e' as c_char, 0, ..];
    if (temp[0] != 't' as c_char) {
        return 1;
    }
    return 0;
}
