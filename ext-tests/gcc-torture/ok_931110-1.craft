// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931110-1.c
// tags: portable c89 needs-libc
// c-note: Bit-fields f:3, g:3, h:10 become plain c_short fields (only f
// c-note: is stored, with 0, so no masking is observable). The anonymous
// c-note: global struct gets the name X110 and small becomes Small110.
// c-note: Accesses to the var global x are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Small110 { f: c_short, g: c_short, h: c_short }
struct X110 { i: i32, s: [10]Small110 }
var x: X110 = X110 { i: 0, s: [Small110 { f: 0, g: 0, h: 0 }, ..] };
fn main() -> i32 {
    for (var i: i32 = 0; i < 10; i += 1) {
        unsafe {
            x.s[i].f = 0;
        }
    }
    exit(0);
    return 0;
}
