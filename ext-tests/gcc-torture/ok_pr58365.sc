// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58365.c
// tags: portable c89 needs-libc
// c-note: the volatile qualifier is dropped. Struct-returning
// c-note: bar copies the var global struct inside unsafe and
// c-note: returns the local. The char return of foo converts i
// c-note: explicitly. var global accesses are in unsafe.
extern "C" {
    fn abort() -> void;
}
struct S { a: i32, b: i32, c: i32, d: i32, e: i32 }
var f: S = S { a: 0, b: 0, c: 0, d: 0, e: 0 };
var g: S = S { a: 0, b: 0, c: 0, d: 0, e: 0 };
var h: S = S { a: 0, b: 0, c: 0, d: 0, e: 0 };
var i: i32 = 1;
fn foo() -> c_char {
    var v: c_char = 0;
    unsafe {
        v = i as c_char;
    }
    return v;
}
fn bar() -> S {
    unsafe {
        var r: S = g;
        if ((foo() as i32) != 0) {
            r = f;
        }
        return r;
    }
}
fn main() -> i32 {
    var hv: S = bar();
    unsafe {
        f.b = 1;
        h = hv;
        if (h.b != 0) {
            abort();
        }
        return 0;
    }
}
