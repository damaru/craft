// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ipa-sra-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped. sizeof(struct small) is
// c-note: folded to the literal 40 (10 ints). calloc comes from cinclude
// c-note: stdlib.h. The free(agg) call is dropped: the cinclude free builtin
// c-note: expects an own(T) pointer (E300), so it has no spelling for a
// c-note: ptr both_u. agg->big/small.data accesses are unsafe (*agg) reads.
// c-note: main keeps its argc/argv signature.
use libc = cinclude("stdlib.h");
struct big_s { data: [1000000]i32 }
struct small_s { data: [10]i32 }
union both_u { big: big_s, small: small_s }
fn foo(fail: i32, agg: ptr both_u) -> i32 {
    var r: i32 = 0;
    if (fail != 0) {
        unsafe {
            r = (*agg).big.data[999999];
        }
    } else {
        unsafe {
            r = (*agg).small.data[0];
        }
    }
    return r;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var agg: ptr both_u = null;
    unsafe {
        agg = libc.calloc(1, 40) as ptr both_u;
    }
    var failv: i32 = 0;
    if (argc > 2000) {
        failv = 1;
    }
    var r: i32 = foo(failv, agg);
    return r;
}
