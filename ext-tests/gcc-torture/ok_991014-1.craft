// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991014-1.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: __SIZE_TYPE__ is usize and the __SIZEOF_LONG__ branch is resolved
// c-note: for LP64 (8-byte size_t): bufsize is (2^62 - 256) built from
// c-note: 65536 * 65536 * 2^30 because large literals and shifts fail in
// c-note: const initialisers; the null-deref offsetof idiom in
// c-note: struct_a_offset is rewritten as sizeof of the buffer array type.
const bufsize: usize = ((65536 as usize) * (65536 as usize) * (1073741824 as usize)) - 256;
struct huge_struct { buf: [bufsize]c_short, a: i32, b: i32, c: i32, d: i32 }
union huge_union { a: i32, buf: [bufsize]c_char }
extern "C" {
    fn abort() diverges;
}
fn union_size() -> usize {
    return sizeof(huge_union);
}
fn struct_size() -> usize {
    return sizeof(huge_struct);
}
fn struct_a_offset() -> usize {
    return sizeof([bufsize]c_short);
}
fn main() -> i32 {
    if (union_size() != sizeof(c_char) * bufsize) {
        abort();
    }
    if (struct_size() != sizeof(c_short) * bufsize + (4 as usize) * sizeof(i32)) {
        abort();
    }
    if (struct_a_offset() < sizeof(c_short) * bufsize) {
        abort();
    }
    return 0;
}
