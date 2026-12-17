// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20041218-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memset becomes memset; dummy1 returning a string
// c-note: literal becomes the file-scope empty_arr; baz's static struct
// c-note: V becomes file-scope v_static. Field accesses through pointers
// c-note: and global accesses are inside unsafe; sizeof(V) is the type
// c-note: spelling of sizeof(struct V).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
}
struct T { b: c_uint, c: c_uint, d: ptr c_uint, e: c_uchar }
struct S { a: c_uint, f: T }
struct U { g: S, h: S }
struct V { i: c_uint, j: U }
const empty_arr: [1]c_char = [0 as c_char];
var v_static: V = V { i: 0 as c_uint, j: U { g: S { a: 0 as c_uint, f: T { b: 0 as c_uint, c: 0 as c_uint, d: null, e: 0 as c_uchar } }, h: S { a: 0 as c_uint, f: T { b: 0 as c_uint, c: 0 as c_uint, d: null, e: 0 as c_uchar } } } };
fn dummy1(x: ptr void) -> ptr void {
    unsafe {
        return (&empty_arr[0]) as ptr void;
    }
}
fn dummy2(x: ptr void, y: ptr void) -> ptr void {
    exit(0);
    return null;
}
fn baz(x: c_uint) -> ptr V {
    unsafe {
        memset((&v_static) as ptr void, 0x55 as c_int, sizeof(V));
        return (&v_static) as ptr V;
    }
}
fn check(x: ptr void, y: ptr S) -> i32 {
    unsafe {
        if ((*y).a != (0 as c_uint) || (*y).f.b != (0 as c_uint) || (*y).f.c != (0 as c_uint) || (*y).f.d != null || (*y).f.e != (0 as c_uchar)) {
            abort();
        }
        return 1;
    }
}
fn bar(x: c_uint, y: ptr void) -> ptr V {
    var tval: T = T { b: 0 as c_uint, c: 0 as c_uint, d: null, e: 0 as c_uchar };
    var u: ptr V = null;
    var vptr: ptr void = dummy1(y);
    if (vptr == null) {
        return null;
    }
    u = baz(sizeof(V) as c_uint);
    unsafe {
        (*u).i = x;
        (*u).j.g.a = 0 as c_uint;
        (*u).j.g.f = tval;
        (*u).j.h.a = 0 as c_uint;
        (*u).j.h.f = tval;
        var gp: ptr S = (&((*u).j.g)) as ptr S;
        var hp: ptr S = (&((*u).j.h)) as ptr S;
        if (check(vptr, gp) == 0 || check(vptr, hp) == 0) {
            return null;
        }
        return u;
    }
}
fn foo(x: ptr c_uint, y: c_uint, z: ptr ptr void) -> i32 {
    var v: ptr void = null;
    var i: c_uint = 0 as c_uint;
    var j: c_uint = 0 as c_uint;
    unsafe {
        *z = null;
        v = null;
    }
    while (i < y) {
        var cval: ptr V = null;
        var pv: ptr void = null;
        unsafe {
            j = *x;
            pv = x as ptr void;
        }
        match (j) {
            1 => { cval = bar(j, pv); }
            default => { cval = null; }
        }
        if (cval != null) {
            unsafe {
                v = dummy2(v, cval as ptr void);
            }
        } else {
            return 1;
        }
        i += (1 as c_uint);
    }
    unsafe {
        *z = v;
    }
    return 0;
}
fn main() -> i32 {
    var one: c_uint = 1 as c_uint;
    var p: ptr void = null;
    foo((&one) as ptr c_uint, 1 as c_uint, (&p) as ptr ptr void);
    abort();
    return 0;
}
