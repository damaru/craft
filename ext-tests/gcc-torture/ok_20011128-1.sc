// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011128-1.c
// tags: portable c89 needs-libc
// c-note: the string initializer for char blah[33] is spelled as its twenty
// c-note: characters with the remaining entries zero-filled.
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var blah: [33]c_char = [
        '0' as c_char, '1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char,
        '5' as c_char, '6' as c_char, '7' as c_char, '8' as c_char, '9' as c_char,
        '0' as c_char, '1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char,
        '5' as c_char, '6' as c_char, '7' as c_char, '8' as c_char, '9' as c_char,
        ..
    ];
    exit(0);
    return 0;
}
