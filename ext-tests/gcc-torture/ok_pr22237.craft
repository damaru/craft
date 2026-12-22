// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/pr22237.c
// tags: portable c89 needs-libc
// c-note: builtins main_test translated standalone (no main invented;
// c-note: the GCC harness provides it). The anonymous union member
// c-note: structs d/e become named structs s_d/s_e (field c kept, the
// c-note: other member is b in both). The file-scope pointers p/q are
// c-note: built in main_test inside unsafe from the var global union v
// c-note: (item-level borrowing of a var global is E401). Union field
// c-note: reads/writes and pointer dereferences are in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct s { a: [256]c_uchar }
struct s_d { b: s, c: i32 }
struct s_e { c: i32, b: s }
union u { d: s_d, e: s_e }
var v: u = u { d: s_d { b: s { a: [0, ..] }, c: 0 } };
var v0: u = u { d: s_d { b: s { a: [0, ..] }, c: 0 } };
var p: ptr s = null;
var q: ptr s = null;
fn rp() -> s {
    unsafe {
        return *p;
    }
}
fn rq() -> s {
    unsafe {
        return *q;
    }
}
fn pq() -> void {
    var tmp: s = rq();
    unsafe {
        *p = tmp;
    }
}
fn qp() -> void {
    var tmp: s = rp();
    unsafe {
        *q = tmp;
    }
}
fn init(sp: ptr s) -> void {
    var spp: ptr s = sp;
    for (var i: i32 = 0; i < 256; i += 1) {
        unsafe {
            (*spp).a[i as usize] = i as c_uchar;
        }
    }
}
fn check(sp: ptr s) -> void {
    var spp: ptr s = sp;
    for (var i: i32 = 0; i < 256; i += 1) {
        unsafe {
            if ((*spp).a[i as usize] != (i as c_uchar)) {
                abort();
            }
        }
    }
}
fn main_test() -> void {
    unsafe {
        p = (&v.d.b) as ptr s;
        q = (&v.e.b) as ptr s;
        v = v0;
        init(p);
        qp();
        check(q);
        v = v0;
        init(q);
        pq();
        check(p);
    }
    exit(0);
}
