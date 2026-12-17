// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20081218-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline attributes dropped. __builtin_memset/__builtin_abort rewritten
// c-note: as byte-pointer loops / abort. sizeof(a) resolved by hand to 520 (two
// c-note: i32 + char[512]); the sizeof(int)!=4 and __CHAR_BIT__!=8 early return is
// c-note: false on this target and dropped. Byte loops run in unsafe over (&a).
struct A { i: i32, j: i32, pad: [512]c_char }
var a: A = A { i: 0, j: 0, pad: [0 as c_char, ..] };
extern "C" {
    fn abort() -> void;
}
fn foo() -> i32 {
    unsafe {
        var pa: ptr c_char = (&a) as ptr c_char;
        var k: usize = 0;
        while (k < 520 as usize) {
            pa[k] = 0x26 as c_char;
            k += 1;
        }
        return a.i;
    }
}
fn bar() -> void {
    unsafe {
        var pa: ptr c_char = (&a) as ptr c_char;
        var k: usize = 0;
        while (k < 520 as usize) {
            pa[k] = 0x36 as c_char;
            k += 1;
        }
        a.i = 0x36363636;
        a.j = 0x36373636;
    }
    return;
}
fn main() -> i32 {
    unsafe {
        if (foo() != 0x26262626) {
            abort();
        }
        var pa: ptr c_char = (&a) as ptr c_char;
        var k: usize = 0;
        while (k < 520 as usize) {
            if (pa[k] != 0x26 as c_char) {
                abort();
            }
            k += 1;
        }
        bar();
        if (a.j != 0x36373636) {
            abort();
        }
        a.j = 0x36363636;
        var k2: usize = 0;
        while (k2 < 520 as usize) {
            if (pa[k2] != 0x36 as c_char) {
                abort();
            }
            k2 += 1;
        }
    }
    return 0;
}
