// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20060929-1.c
// tags: portable c89 needs-libc
// c-note: the combined post-increments in foo/bar/baz are sequenced
// c-note: explicitly (save the old pointee, advance the pointers, then
// c-note: store); both pointer parameters are var because the C code
// c-note: increments them; pointer differences use usize casts inside
// c-note: unsafe and compare against sizeof(i32) for the -1 offset.
extern "C" {
    fn abort() -> void;
}
fn foo(var pp: ptr ptr i32, var qq: ptr i32) -> void {
    unsafe {
        var oldp: ptr i32 = *pp;
        var val: i32 = *qq;
        qq = qq + 1;
        *oldp = val;
        *pp = oldp + 1;
    }
}
fn bar(var pp: ptr ptr i32, var qq: ptr i32) -> void {
    unsafe {
        var val: i32 = *qq;
        qq = qq + 1;
        **pp = val;
        var oldp: ptr i32 = *pp;
        *pp = oldp + 1;
    }
}
fn baz(var pp: ptr ptr i32, var qq: ptr i32) -> void {
    unsafe {
        var val: i32 = *qq;
        qq = qq + 1;
        **pp = val;
        var oldp: ptr i32 = *pp;
        *pp = oldp + 1;
    }
}
fn main() -> i32 {
    var i: i32 = 42;
    var j: i32 = 0;
    var p: ptr i32 = (&i) as ptr i32;
    foo((&p) as ptr ptr i32, (&j) as ptr i32);
    unsafe {
        var d1: usize = (p as usize) - (((&i) as ptr i32) as usize);
        if (d1 != sizeof(i32) || j != 0 || i != 0) {
            abort();
        }
    }
    i = 43;
    p = (&i) as ptr i32;
    bar((&p) as ptr ptr i32, (&j) as ptr i32);
    unsafe {
        var d2: usize = (p as usize) - (((&i) as ptr i32) as usize);
        if (d2 != sizeof(i32) || j != 0 || i != 0) {
            abort();
        }
    }
    i = 44;
    p = (&i) as ptr i32;
    baz((&p) as ptr ptr i32, (&j) as ptr i32);
    unsafe {
        var d3: usize = (p as usize) - (((&i) as ptr i32) as usize);
        if (d3 != sizeof(i32) || j != 0 || i != 0) {
            abort();
        }
    }
    return 0;
}
