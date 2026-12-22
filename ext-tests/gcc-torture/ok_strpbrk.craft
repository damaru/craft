// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strpbrk.c
// tags: portable c89 needs-libc gcc-ext
// c-note: GCC builtins harness test translated standalone
// c-note: (main_test as a plain fn, no main invented). The
// c-note: __builtin_strpbrk call becomes the plain extern
// c-note: strpbrk already used. C fn is renamed fnq (fn is a
// c-note: keyword) and its bar parameter is declared var (the C
// c-note: *bar-- assigns to it, sequenced as read then decrement
// c-note: inside unsafe). String literals become const c_char
// c-note: arrays; the foo[] pointer array is a var array filled
// c-note: inside unsafe in main_test.
extern "C" {
    fn abort() -> void;
    fn strpbrk(s1: ptr const c_char, s2: ptr const c_char) -> ptr c_char;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
const helloworld: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const byebye: [14]c_char = ['b' as c_char, 'y' as c_char, 'e' as c_char, ' ' as c_char, 'b' as c_char, 'y' as c_char, 'e' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const llo_world: [10]c_char = ['l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
const lrooo: [6]c_char = ['l' as c_char, 'r' as c_char, 'o' as c_char, 'o' as c_char, 'o' as c_char, 0];
const empty: [1]c_char = [0];
const h_arr: [2]c_char = ['h' as c_char, 0];
const w_arr: [2]c_char = ['w' as c_char, 0];
const o_arr: [2]c_char = ['o' as c_char, 0];
fn fnq(foo: ptr const c_char, var bar: ptr ptr const c_char) -> void {
    unsafe {
        var ep: ptr const c_char = (&empty[0]) as ptr const c_char;
        var fooc: ptr c_char = foo as ptr c_char;
        if (strcmp(strpbrk((&helloworld[0]) as ptr const c_char, (&lrooo[0]) as ptr const c_char), (&llo_world[0]) as ptr const c_char) != (0 as c_int)) { abort(); }
        if (strpbrk(foo, ep) != null) { abort(); }
        if (strpbrk(foo + 4, ep) != null) { abort(); }
        var t: ptr const c_char = *bar;
        bar = bar - 1;
        if (strpbrk(t, ep) != null) { abort(); }
        if (strpbrk(*bar, (&h_arr[0]) as ptr const c_char) != fooc) { abort(); }
        if (strpbrk(foo, (&h_arr[0]) as ptr const c_char) != fooc) { abort(); }
        if (strpbrk(foo, (&w_arr[0]) as ptr const c_char) != fooc + 6) { abort(); }
        if (strpbrk(foo + 6, (&o_arr[0]) as ptr const c_char) != fooc + 7) { abort(); }
        if (strpbrk(foo + 6, (&o_arr[0]) as ptr const c_char) != fooc + 7) { abort(); }
    }
}
fn main_test() -> void {
    var fooa: [2]ptr const c_char = [null, null];
    unsafe {
        fooa[0] = (&helloworld[0]) as ptr const c_char;
        fooa[1] = (&byebye[0]) as ptr const c_char;
        fnq(fooa[0], (&fooa[1]) as ptr ptr const c_char);
    }
}
