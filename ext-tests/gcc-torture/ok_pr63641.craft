// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr63641.c
// tags: portable c89 needs-libc gcc-ext
// c-note: goto lab becomes early returns; the empty asm volatile
// c-note: memory barrier and noinline/noclone attributes are
// c-note: dropped; tables tab1/tab2 are never written so they are
// c-note: const; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
const tab1: [32]c_char = [1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 0 as c_char, 0 as c_char, 1 as c_char, 0 as c_char, 0 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 0 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char];
const tab2: [64]c_char = [1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 0 as c_char, 0 as c_char, 1 as c_char, 0 as c_char, 0 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 1 as c_char, 1 as c_char, 1 as c_char, 1 as c_char];
fn foo_fn(b: c_uchar) -> i32 {
    if ((0 as c_uchar) <= b && b <= (8 as c_uchar)) {
        return 1;
    }
    if (b == (11 as c_uchar)) {
        return 1;
    }
    if ((14 as c_uchar) <= b && b <= (26 as c_uchar)) {
        return 1;
    }
    if ((28 as c_uchar) <= b && b <= (31 as c_uchar)) {
        return 1;
    }
    return 0;
}
fn bar_fn(b: c_uchar) -> i32 {
    if ((0 as c_uchar) <= b && b <= (8 as c_uchar)) {
        return 1;
    }
    if (b == (11 as c_uchar)) {
        return 1;
    }
    if ((14 as c_uchar) <= b && b <= (26 as c_uchar)) {
        return 1;
    }
    if ((60 as c_uchar) <= b && b <= (63 as c_uchar)) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    for (var i: i32 = 0; i < 256; i += 1) {
        var exp1: i32 = if (i < 32) { tab1[i as usize] as i32 } else { 0 };
        if (foo_fn(i as c_uchar) != exp1) {
            abort();
        }
    }
    for (var j: i32 = 0; j < 256; j += 1) {
        var exp2: i32 = if (j < 64) { tab2[j as usize] as i32 } else { 0 };
        if (bar_fn(j as c_uchar) != exp2) {
            abort();
        }
    }
    return 0;
}
