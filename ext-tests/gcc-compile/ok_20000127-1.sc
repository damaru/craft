// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000127-1.c
// tags: portable c89
// c-note: C declarator "double bar(void), c;" splits into an extern fn bar
// c-note: and a var global c; reading c is sequenced through cv inside
// c-note: unsafe. All float/int conversions are explicit as casts.
extern "C" {
    fn bar() -> f64;
}
var c: f64 = 0.0;
fn foo() -> i32 {
    var a: f64 = 0.0;
    var b: f64 = 0.0;
    var i: i32 = (bar() + bar()) as i32;
    a = i as f64;
    i += 1;
    a += 0.1;
    var cv: f64 = 0.0;
    unsafe {
        cv = c;
    }
    i = (cv + (i as f64)) as i32;
    return i;
}
