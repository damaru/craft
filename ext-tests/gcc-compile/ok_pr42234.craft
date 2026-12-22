// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42234.c
// tags: portable c89
// c-note: dg -g line dropped. The function-local struct S is moved to
// c-note: file scope (local type definitions are not supported). The
// c-note: e = x && d.s assignment becomes a bool converted to c_uint.
// c-note: The else for loop over unsigned e is a while loop (e -= 1
// c-note: wraps past 0 and exits, as in C).
struct S {
    s: i32
}
fn foo(x: i32) -> void {
    var d: S = S { s: 1 };
    var e: c_uint = 1;
    if (x != 0) {
        var cond: bool = (x != 0) && (d.s != 0);
        if (cond) {
            e = 1 as c_uint;
        }
    } else {
        e = 0 as c_uint;
        while (e <= (3 as c_uint)) {
            e -= 1 as c_uint;
        }
    }
    e += 1 as c_uint;
}
