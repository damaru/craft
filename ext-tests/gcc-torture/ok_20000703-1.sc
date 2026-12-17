// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000703-1.c
// tags: portable c89 needs-libc
// c-note: __builtin_memcpy/__builtin_memset become extern "C" memcpy/memset
// c-note: with c99.sc spellings. The "abc" and "01234567890123456" string
// c-note: literals become c_char arrays passed as ptr const void; bar's
// c-note: statement expression is reduced to its memset call (the returned s
// c-note: is discarded); sizeof(struct baz) becomes sizeof(baz); pointer
// c-note: field accesses and ptr-to-void casts are inside unsafe.
struct baz { a: [17]c_char, b: [3]c_char, c: c_uint, d: c_uint }
const abc: [3]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char];
const digits: [17]c_char = [
    '0' as c_char, '1' as c_char, '2' as c_char, '3' as c_char,
    '4' as c_char, '5' as c_char, '6' as c_char, '7' as c_char,
    '8' as c_char, '9' as c_char, '0' as c_char, '1' as c_char,
    '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char,
    '6' as c_char,
];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
}
fn foo(p: ptr baz, c: c_uint, d: c_uint) -> void {
    unsafe {
        memcpy((&(*p).b[0]) as ptr void, (&abc[0]) as ptr const void, 3);
        (*p).c = c;
        (*p).d = d;
    }
}
fn bar(p: ptr baz, c: c_uint, d: c_uint) -> void {
    unsafe {
        memset(p as ptr void, 0, sizeof(baz));
        memcpy((&(*p).a[0]) as ptr void, (&digits[0]) as ptr const void, 17);
        memcpy((&(*p).b[0]) as ptr void, (&abc[0]) as ptr const void, 3);
        (*p).c = c;
        (*p).d = d;
    }
}
fn main() -> i32 {
    var p: baz = baz { a: [0, ..], b: [0, ..], c: 0, d: 0 };
    foo((&p) as ptr baz, 71, 18);
    if (p.c != 71 || p.d != 18) {
        abort();
    }
    bar((&p) as ptr baz, 59, 26);
    if (p.c != 59 || p.d != 26) {
        abort();
    }
    exit(0);
    return 0;
}
