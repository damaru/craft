// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010426-1.c
// tags: portable c89 gcc-ext
// c-note: the anonymous element struct is named anon_ac; __noreturn__ on
// c-note: bar is dropped (no SafeC spelling); string literals assigned to
// c-note: char* fields become local c_char arrays; globals a/b/c are
// c-note: accessed inside unsafe and c increments are sequenced.
struct anon_ac {
    m: ptr c_char,
    n: c_long,
}
var a: [20]anon_ac = [anon_ac { m: null, n: 0 }, ..];
var b: i32 = 20;
var c: i32 = 0;
extern "C" {
    fn bar() -> void;
}
fn foo(x: i32) -> i32 {
    for (var i: i32 = 0; i < x; i += 1) {
        var sa: [2]c_char = ['a' as c_char, 0];
        var sb: [2]c_char = ['b' as c_char, 0];
        var sc: [2]c_char = ['c' as c_char, 0];
        var stop: bool = false;
        unsafe {
            a[0].m = (&sa[0]) as ptr c_char;
            a[0].n = 10;
            c = 1;
            a[c as usize].m = (&sb[0]) as ptr c_char;
            a[c as usize].n = 32;
            c += 1;
        }
        unsafe {
            stop = c >= b;
        }
        if (stop) {
            bar();
        }
        unsafe {
            a[c as usize].m = (&sc[0]) as ptr c_char;
            a[c as usize].n = 80;
            c += 1;
            stop = c >= b;
        }
        if (stop) {
            bar();
        }
    }
    return 0;
}