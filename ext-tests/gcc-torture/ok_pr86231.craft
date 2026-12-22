// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr86231.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa dropped; ONE/TWO void* constants are built in each
// c-note: function by integer-to-pointer casts inside unsafe; foo's
// c-note: first parameter is var because C assigns to it.
extern "C" {
    fn abort() -> void;
}
var v: [8]i32 = [0, ..];
fn foo(var p: ptr void, x: i32) -> i32 {
    var one: ptr void = null;
    var two: ptr void = null;
    unsafe {
        one = (1 as c_long) as ptr void;
        two = (2 as c_long) as ptr void;
    }
    if (p == one) {
        return 0;
    }
    if (p == null) {
        p = if (x != 0) { two } else { one };
    }
    return if (p == one) { 0 } else { 1 };
}
fn main() -> i32 {
    var one: ptr void = null;
    var two: ptr void = null;
    var vp: ptr void = null;
    unsafe {
        one = (1 as c_long) as ptr void;
        two = (2 as c_long) as ptr void;
        vp = (&v[7]) as ptr void;
    }
    if (foo(null, 0) != 0
        || foo(null, 1) != 1
        || foo(one, 0) != 0
        || foo(one, 1) != 0
        || foo(two, 0) != 1
        || foo(two, 1) != 1
        || foo(vp, 0) != 1
        || foo(vp, 1) != 1) {
        abort();
    }
    return 0;
}
