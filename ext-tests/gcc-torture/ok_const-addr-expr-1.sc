// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/const-addr-expr-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the name fields are set to null (the test only reads uaattrid
// c-note: through the computed pointers). The Upgd_minor_ID pointers are
// c-note: built in main inside unsafe from the Upgrade_items base instead
// c-note: of file-scope address-of-element expressions. The unused
// c-note: argc/argv parameters of main are dropped.
struct FOO { uaattrid: i32, name: ptr c_char }
var Upgrade_items: [3]FOO = [FOO { uaattrid: 1, name: null }, FOO { uaattrid: 2, name: null }, FOO { uaattrid: 0, name: null }];
var Upgd_minor_ID: ptr i32 = null;
var Upgd_minor_ID1: ptr i32 = null;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    unsafe {
        var base: ptr FOO = (&Upgrade_items[0]) as ptr FOO;
        var p1: ptr FOO = base + 1;
        Upgd_minor_ID = (&(*p1).uaattrid) as ptr i32;
        Upgd_minor_ID1 = (&(*base).uaattrid) as ptr i32;
        if (*Upgd_minor_ID != 2) {
            abort();
        }
        if (*Upgd_minor_ID1 != 1) {
            abort();
        }
    }
    return 0;
}
