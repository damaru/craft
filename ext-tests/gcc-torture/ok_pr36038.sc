// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr36038.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memcmp becomes an element loop over list and
// c-note: expect, and __builtin_abort becomes abort. markstack_ptr[-1]
// c-note: and [-2] become copied local pointers offset by -1 and -2
// c-note: inside unsafe. Pointer subtraction (sp - stack_base) casts
// c-note: both pointers to usize inside unsafe and divides by the
// c-note: 8-byte element size. *dst-- = *src-- is sequenced as read,
// c-note: store, then decrement both pointers. The file-scope var
// c-note: globals are accessed inside unsafe. The second loop
// c-note: counter is named k (a second for loop over i in one block
// c-note: is rejected).
extern "C" {
    fn abort() -> void;
}
var list: [10]c_longlong = [0, ..];
var expect: [10]c_longlong = [0, 1, 2, 3, 4, 4, 5, 6, 7, 9];
var stack_base: ptr c_longlong = null;
var indices: [10]i32 = [0, ..];
var markstack_ptr: ptr i32 = null;
fn doit() -> void {
    var sb: ptr c_longlong = null;
    var mp: ptr i32 = null;
    unsafe {
        sb = stack_base;
        mp = markstack_ptr;
    }
    var sp: ptr c_longlong = null;
    unsafe {
        sp = sb + 5;
    }
    var diff: i32 = 2;
    var mp1: ptr i32 = mp;
    var mp2: ptr i32 = mp;
    var m1v: i32 = 0;
    var m2v: i32 = 0;
    unsafe {
        mp1 = mp1 + (-1);
        mp2 = mp2 + (-2);
        m1v = *mp1;
        m2v = *mp2;
    }
    var shift: i32 = diff - (m1v - m2v);
    var elemdiff: i32 = 0;
    unsafe {
        var du: usize = (sp as usize) - (sb as usize);
        elemdiff = (du / (8 as usize)) as i32;
    }
    var count: i32 = elemdiff - m1v + 2;
    var src: ptr c_longlong = sp;
    var dst: ptr c_longlong = sp;
    unsafe {
        sp = sp + shift;
        dst = sp;
    }
    while (true) {
        count -= 1;
        if (count == 0) {
            break;
        }
        var sv: c_longlong = 0 as c_longlong;
        unsafe {
            sv = *src;
            *dst = sv;
            src = src + (-1);
            dst = dst + (-1);
        }
    }
}
fn main() -> i32 {
    for (var i: i32 = 0; i < 10; i += 1) {
        unsafe {
            list[i as usize] = i as c_longlong;
        }
    }
    unsafe {
        markstack_ptr = (&indices[9 as usize]) as ptr i32;
        stack_base = (&list[2 as usize]) as ptr c_longlong;
    }
    var mp: ptr i32 = null;
    unsafe {
        mp = markstack_ptr;
    }
    var mp1: ptr i32 = mp;
    var mp2: ptr i32 = mp;
    unsafe {
        mp1 = mp1 + (-1);
        mp2 = mp2 + (-2);
        *mp1 = 2;
        *mp2 = 1;
    }
    doit();
    for (var k: i32 = 0; k < 10; k += 1) {
        var lv: c_longlong = 0 as c_longlong;
        var ev: c_longlong = 0 as c_longlong;
        unsafe {
            lv = list[k as usize];
            ev = expect[k as usize];
        }
        if (lv != ev) {
            abort();
        }
    }
    return 0;
}
