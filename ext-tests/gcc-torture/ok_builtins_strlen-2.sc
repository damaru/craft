// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strlen-2.c
// tags: portable c89 needs-libc
// c-note: builtins harness test translated standalone (main_test as a plain
// c-note: fn, no main invented). String literals become const c_char
// c-note: arrays; the size_t globals and inside_main are accessed inside
// c-note: unsafe. Post-increments (g++, h++, i++, k++) and foo's ++l are
// c-note: sequenced explicitly before the strlen calls, as in C.

extern "C" {
    fn abort() -> void;
    fn strlen(s: ptr const c_char) -> usize;
}
const sfoo: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0];
const sbar: [4]c_char = ['b' as c_char, 'a' as c_char, 'r' as c_char, 0];
const sbaz: [4]c_char = ['b' as c_char, 'a' as c_char, 'z' as c_char, 0];
const sxfoo: [5]c_char = ['x' as c_char, 'f' as c_char, 'o' as c_char, 'o' as c_char, 0];
var inside_main: i32 = 0;
var g: usize = 0 as usize;
var h: usize = 0 as usize;
var i: usize = 0 as usize;
var j: usize = 0 as usize;
var k: usize = 0 as usize;
var l: usize = 0 as usize;
fn foo() -> usize {
    unsafe {
        l = l + (1 as usize);
        return l;
    }
}
fn main_test() -> void {
    unsafe {
        var arg: ptr const c_char = null;
        var lv: usize = 0 as usize;
        if (i != (0 as usize)) {
            arg = (&sfoo[1]) as ptr const c_char;
        } else if (j != (0 as usize)) {
            arg = (&sbar[1]) as ptr const c_char;
        } else {
            arg = (&sbaz[1]) as ptr const c_char;
        }
        if (strlen(arg) != (2 as usize)) {
            abort();
        }
        lv = g;
        g = g + (1 as usize);
        if (lv != (0 as usize)) {
            arg = (&sfoo[0]) as ptr const c_char;
        } else {
            arg = (&sbar[0]) as ptr const c_char;
        }
        if (strlen(arg) != (3 as usize) || g != (1 as usize)) {
            abort();
        }
        lv = h;
        h = h + (1 as usize);
        if (lv != (0 as usize)) {
            arg = (&sxfoo[1]) as ptr const c_char;
        } else {
            arg = (&sbar[0]) as ptr const c_char;
        }
        if (strlen(arg) != (3 as usize) || h != (1 as usize)) {
            abort();
        }
        i = i + (1 as usize);
        arg = (&sbaz[0]) as ptr const c_char;
        if (strlen(arg) != (3 as usize) || i != (1 as usize)) {
            abort();
        }
        inside_main = 0;
        lv = k;
        k = k + (1 as usize);
        if (j != (0 as usize)) {
            arg = (&sfoo[0]) as ptr const c_char + lv;
        } else {
            arg = (&sbar[0]) as ptr const c_char + lv;
        }
        if (strlen(arg) != (3 as usize) || k != (1 as usize)) {
            abort();
        }
        lv = foo();
        if (lv != (0 as usize)) {
            arg = (&sfoo[0]) as ptr const c_char;
        } else {
            arg = (&sbar[0]) as ptr const c_char;
        }
        if (strlen(arg) != (3 as usize) || l != (1 as usize)) {
            abort();
        }
    }
}
