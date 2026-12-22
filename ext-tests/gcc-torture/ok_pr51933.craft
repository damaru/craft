// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr51933.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noclone, noinline)) annotations are dropped.
// c-note: the asm volatile literal-pool barriers in foo are dropped;
// c-note: foo becomes empty. globals v1/v2/v3 are renamed gv1/gv2/gv3
// c-note: and accessed inside unsafe. __builtin_memcmp against the
// c-note: expected string becomes an element comparison against a
// c-note: local char array; __builtin_abort becomes abort.
var gv1: c_schar = 0 as c_schar;
var gv2: [256]c_uchar = [0 as c_uchar, ..];
var gv3: [256]c_uchar = [0 as c_uchar, ..];
extern "C" {
    fn abort() -> void;
}
fn foo() -> void {
}
fn bar_fn(x: i32, y: ptr c_ushort, z: ptr c_char) -> i32 {
    var v1v: i32 = 0;
    unsafe {
        v1v = gv1 as i32;
    }
    if (v1v == 0) {
        foo();
    }
    unsafe {
        for (var i: i32 = 0; i < x; i += 1) {
            var u: c_ushort = y[i as usize];
            var ch: c_char = 0 as c_char;
            if (u < (0x0100 as i32) as c_ushort) {
                ch = gv2[u as usize] as c_char;
            } else {
                ch = gv3[(u & (0xff as c_ushort)) as usize] as c_char;
            }
            z[i as usize] = ch;
        }
        z[x as usize] = 0 as c_char;
    }
    return x;
}
fn main() -> i32 {
    var buf: [18]c_char = [0 as c_char, ..];
    var sarr: [18]c_ushort = [0 as c_ushort, ..];
    var carr: [18]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 'h' as c_char, 'i' as c_char, 'j' as c_char, 'k' as c_char, 'l' as c_char, 'm' as c_char, 'n' as c_char, 'o' as c_char, 'p' as c_char, 'q' as c_char, 0 as c_char];
    unsafe {
        for (var i: i32 = 0; i < 256; i += 1) {
            gv2[i as usize] = i as c_uchar;
            gv3[i as usize] = (i + 1) as c_uchar;
        }
    }
    for (var i: i32 = 0; i < 18; i += 1) {
        sarr[i as usize] = carr[i as usize] as c_ushort;
    }
    sarr[5] = sarr[5] | ((0x600 as i32) as c_ushort);
    sarr[6] = sarr[6] | ((0x500 as i32) as c_ushort);
    sarr[11] = sarr[11] | ((0x2000 as i32) as c_ushort);
    sarr[15] = sarr[15] | ((0x500 as i32) as c_ushort);
    foo();
    var res: i32 = bar_fn(17, (&sarr[0]) as ptr c_ushort, (&buf[0]) as ptr c_char);
    var expected: [18]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'g' as c_char, 'h' as c_char, 'h' as c_char, 'i' as c_char, 'j' as c_char, 'k' as c_char, 'm' as c_char, 'm' as c_char, 'n' as c_char, 'o' as c_char, 'q' as c_char, 'q' as c_char, 0 as c_char];
    var bad: bool = false;
    for (var k: i32 = 0; k < 18; k += 1) {
        if (buf[k as usize] != expected[k as usize]) {
            bad = true;
        }
    }
    if (res != 17 || bad) {
        abort();
    }
    return 0;
}
