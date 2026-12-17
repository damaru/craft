// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr48161.c
// tags: portable c89
// c-note: the anonymous struct holding b is named H. Field reads
// c-note: through pointers and the var global h are inside unsafe;
// c-note: the repeated baz calls and ternary terms are sequenced
// c-note: through locals (C leaves their order unspecified).
struct T {
    u: i32
}
struct G {
    l: i32,
    t: i32,
    r: i32
}
struct V {
    v: [10]G
}
struct H {
    b: V
}
var h: ptr H = null;
extern "C" {
    fn bar() -> void;
}
fn baz(x: ptr V, y: c_uint) -> ptr G {
    var rp: ptr G = null;
    unsafe {
        rp = (&(*x).v[y as usize]) as ptr G;
    }
    return rp;
}
fn foo(x: ptr T, y: ptr T) -> i32 {
    var xu: c_uint = 0;
    var yu: c_uint = 0;
    unsafe {
        xu = (*x).u as c_uint;
        yu = (*y).u as c_uint;
    }
    var hv: ptr V = null;
    unsafe {
        if (h != null) {
            hv = (&(*h).b) as ptr V;
        }
    }
    var p1: ptr G = baz(hv, yu);
    var t1: i32 = 0;
    unsafe {
        t1 = (*p1).t;
    }
    var p1b: ptr G = baz(hv, yu);
    var t1b: i32 = 0;
    unsafe {
        t1b = (*p1b).t;
    }
    var term1: i32 = if (t1 != 0) { t1b } else { 0 };
    var p2: ptr G = baz(hv, xu);
    var rval: i32 = 0;
    unsafe {
        rval = (*p2).r;
    }
    var p3: ptr G = baz(hv, xu);
    var tval: i32 = 0;
    unsafe {
        tval = (*p3).t;
    }
    var third: i32 = if (tval > 0) { 5 } else { 0 };
    if ((term1 - rval - third) != 0) {
        return 1;
    }
    bar();
    return 0;
}
