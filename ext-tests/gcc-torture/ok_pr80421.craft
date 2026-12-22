// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr80421.c
// tags: portable c89 needs-libc gcc-ext
// c-note: baz is variadic in C and also contains an asm barrier; it is
// c-note: concretised to a single ptr const c_char argument (every call
// c-note: passes one format string) keeping only the *t == 'T' check;
// c-note: __attribute__ dropped; string literals become const c_char
// c-note: arrays; foo's char switch matches on the i32 codes; uninitialised
// c-note: e is zero-initialised; pointer arithmetic/indexing is in unsafe.
const s_xfmt: [6]c_char = [120, 32, 37, 99, 10, 0];
const s_def: [14]c_char = [99, 97, 115, 101, 32, 100, 101, 102, 97, 117, 108, 116, 10, 0];
const s_never: [31]c_char = [84, 104, 105, 115, 32, 115, 104, 111, 117, 108, 100, 32, 110, 101, 118, 101, 114, 32, 98, 101, 32, 114, 101, 97, 99, 104, 101, 100, 46, 10, 0];
const s_d: [10]c_char = [99, 97, 115, 101, 32, 39, 68, 39, 10, 0];
const s_i: [10]c_char = [99, 97, 115, 101, 32, 39, 73, 39, 10, 0];
extern "C" {
    fn abort() -> void;
}
fn baz(t: ptr const c_char) -> void {
    var ch: c_char = 0 as c_char;
    unsafe {
        ch = *t;
    }
    if (ch == 'T' as c_char) {
        abort();
    }
}
fn foo(x: c_char) -> c_uint {
    baz((&s_xfmt[0]) as ptr const c_char);
    match (x as i32) {
        68 => {
            baz((&s_d[0]) as ptr const c_char);
            return 0 as c_uint;
        }
        73 => {
            baz((&s_i[0]) as ptr const c_char);
            return 0 as c_uint;
        }
        default => {
            baz((&s_def[0]) as ptr const c_char);
            if (x == 'D' as c_char || x == 'I' as c_char) {
                baz((&s_never[0]) as ptr const c_char);
            }
            return 0 as c_uint;
        }
    }
}
fn bar() -> void {
    var a: i32 = 2;
    var b: i32 = 5;
    var carr: [420]c_char = [
        2, 4, 1, 2, 5, 5, 2, 4, 4, 0,
        0, 0, 0, 0, 0, 3, 4, 4, 2, 4,
        1, 2, 5, 5, 2, 4, 1, 0, 0, 0,
        2, 4, 4, 3, 4, 3, 3, 5, 1, 3,
        5, 5, 2, 4, 4, 2, 4, 1, 3, 5,
        3, 3, 5, 1, 3, 5, 1, 2, 4, 4,
        2, 4, 2, 3, 5, 1, 3, 5, 1, 3,
        5, 5, 2, 4, 1, 2, 4, 2, 3, 5,
        3, 3, 5, 1, 3, 5, 5, 2, 4, 1,
        2, 4, 1, 3, 5, 3, 3, 5, 1, 3,
        5, 5, 2, 4, 4, 2, 4, 1, 3, 5,
        3, 3, 5, 1, 3, 5, 1, 2, 4, 1,
        2, 4, 2, 3, 5, 1, 3, 5, 1, 3,
        5, 1, 2, 4, 1, 2, 4, 1, 3, 5,
        1, 3, 5, 1, 3, 5, 1, 2, 4, 4,
        2, 4, 1, 3, 5, 1, 3, 5, 1, 3,
        5, 5, 2, 4, 4, 2, 4, 2, 3, 5,
        3, 3, 5, 1, 3, 5, 5, 2, 4, 4,
        2, 4, 1, 3, 5, 3, 3, 5, 1, 3,
        5, 1, 2, 5, 5, 2, 4, 2, 3, 5,
        1, 3, 4, 1, 3, 5, 1, 2, 5, 5,
        2, 4, 1, 2, 5, 1, 3, 5, 3, 3,
        5, 1, 2, 5, 5, 2, 4, 2, 2, 5,
        1, 3, 5, 3, 3, 5, 1, 2, 5, 1,
        2, 4, 1, 2, 5, 2, 3, 5, 1, 3,
        5, 1, 2, 5, 1, 2, 4, 2, 2, 5,
        1, 3, 5, 1, 3, 5, 1, 2, 5, 5,
        2, 4, 2, 2, 5, 2, 3, 5, 3, 3,
        5, 1, 2, 5, 5, 2, 4, 2, 2, 5,
        2, 3, 5, 3, 3, 5, 1, 2, 5, 5,
        2, 4, 2, 2, 5, 1, 3, 5, 3, 3,
        5, 1, 2, 5, 5, 2, 4, 2, 2, 5,
        1, 3, 5, 3, 3, 5, 1, 2, 5, 1,
        2, 4, 1, 2, 5, 2, 3, 5, 1, 3,
        5, 1, 2, 5, 5, 2, 4, 2, 2, 5,
        2, 3, 5, 3, 3, 5, 1, 2, 5, 5,
        2, 4, 1, 2, 5, 1, 3, 5, 3, 3,
        5, 1, 2, 5, 5, 2, 4, 2, 2, 5,
        1, 3, 5, 3, 3, 5, 1, 2, 5, 5,
        2, 4, 2, 2, 5, 1, 3, 5, 3, 3,
        5, 1, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    ];
    var fptr: ptr c_char = null;
    var i1: i32 = 26;
    var j: i32 = 25;
    var e: i32 = 0;
    var g: i32 = 0;
    var h: i32 = 2;
    var k: c_char = 'M' as c_char;
    var l: c_char = 'M' as c_char;
    unsafe {
        fptr = (&carr[0]) as ptr c_char + 390;
    }
    while (i1 > 0) {
        var x: i32 = i1 - a;
        if (x <= 0) {
            x = 0;
        }
        x = j - x;
        g = x * 3 + h;
        var fv: i32 = 0;
        unsafe {
            fv = fptr[g as usize] as i32;
        }
        match (fv) {
            1 => {
                i1 -= 1;
                j -= 1;
                h = 2;
                unsafe {
                    fptr = fptr - ((b * 3) as isize);
                }
                k = 'M' as c_char;
            }
            2 => {
                i1 -= 1;
                h = 0;
                unsafe {
                    fptr = fptr - ((b * 3) as isize);
                }
                k = 'I' as c_char;
            }
            3 => {
                i1 -= 1;
                h = 2;
                unsafe {
                    fptr = fptr - ((b * 3) as isize);
                }
                k = 'I' as c_char;
            }
            4 => {
                j -= 1;
                h = 1;
                k = 'D' as c_char;
            }
            5 => {
                j -= 1;
                h = 2;
                k = 'D' as c_char;
            }
            default => {
            }
        }
        if (k == l) {
            e += 1;
        } else {
            foo(l);
            l = k;
        }
    }
}
fn main() -> i32 {
    var l: c_char = 'D' as c_char;
    foo(l);
    bar();
    return 0;
}
