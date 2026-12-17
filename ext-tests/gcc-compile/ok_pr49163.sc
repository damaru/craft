// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr49163.c
// tags: portable c89 gcc-ext
// c-note: dg lines are dropped. The packed 18-bit bit-field f0 in
// c-note: S1 becomes a plain c_uint field (only f1 is read, layout
// c-note: unobserved); packed is dropped. *(int *)sptr type-punning
// c-note: is kept via pointer casts inside unsafe. The global named
// c-note: ptr is renamed ptrv (keyword).
struct S1 {
    f0: c_uint,
    f1: i32
}
struct S2 {
    f0: c_longlong,
    f1: i32
}
var s1: S1 = S1 { f0: 0, f1: 0 };
var s2: S2 = S2 { f0: 0, f1: 0 };
var s2array: [2][1]S2 = [[S2 { f0: 0, f1: 0 }], ..];
var sptr: ptr ptr S2 = null;
var i: i32 = 0;
var ptrv: ptr i32 = null;
extern "C" {
    fn bar(a: c_char, b: c_longlong, c: ptr i32, d: c_longlong, e: c_longlong) -> i32;
    fn baz() -> i32;
}
fn foo(arg: ptr i32) -> void {
    var iv: i32 = 0;
    unsafe {
        i = 0;
        iv = i;
    }
    while (iv < 1) {
        var first: i32 = 0;
        unsafe {
            var sp: ptr S2 = *sptr;
            var ip: ptr i32 = sp as ptr i32;
            first = *ip;
            *arg = first;
        }
        var s2f1: i32 = 0;
        var a00: c_longlong = 0;
        var s1f1: i32 = 0;
        var pval: i32 = 0;
        var pptr: ptr i32 = null;
        unsafe {
            s2f1 = s2.f1;
            a00 = s2array[1][0].f0;
            s1f1 = s1.f1;
            pptr = ptrv;
            pval = *ptrv;
        }
        var aval: i32 = 0;
        unsafe {
            aval = *arg;
        }
        var inner: i32 = bar(a00 as c_char, aval as c_longlong, pptr, s1f1 as c_longlong, pval as c_longlong);
        var outer: i32 = bar(first as c_char, s2f1 as c_longlong, pptr, inner as c_longlong, aval as c_longlong);
        unsafe {
            *ptrv = outer;
        }
        var stepv: i32 = baz();
        unsafe {
            i = stepv;
            iv = i;
        }
    }
}
