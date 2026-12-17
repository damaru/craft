// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000718.c
// tags: portable c89
// c-note: the for increment i++, arg++ is sequenced after the body
// c-note: (with arg stepped inside unsafe); the two steps commute.
extern "C" {
    fn foo(x: f64, y: f64) -> f64;
    fn bar(p: ptr f32, q: ptr i32) -> void;
}
fn baz(var arg: ptr i32) -> void {
    var tmp: f32 = foo(2.0, 1.0) as f32;
    var i: c_uint = 0;
    var junk: [64]c_short = [0, ..];
    while (i < (10 as c_uint)) {
        bar((&tmp) as ptr f32, arg);
        unsafe {
            arg = arg + 1;
        }
        i += 1;
    }
}
