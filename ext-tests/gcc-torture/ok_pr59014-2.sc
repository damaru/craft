// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr59014-2.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: sizeof(long long)/sizeof(int) keep their type forms
// c-note: and shift_half is computed from sizeof(i32) (16). The
// c-note: (int)x casts are explicit i32 conversions. The
// c-note: noinline/noclone attributes are dropped and
// c-note: __builtin_abort is abort.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_longlong, y: c_longlong) -> c_longlong {
    var bw: i32 = (x as i32) | (y as i32);
    if (bw != 0) {
        return (6 as c_longlong);
    }
    return x + y;
}
fn main() -> i32 {
    if (sizeof(c_longlong) == sizeof(i32)) {
        return 0;
    }
    var shift_half: i32 = ((sizeof(i32) * (8 as usize)) / (2 as usize)) as i32;
    var shl: c_longlong = shift_half as c_longlong;
    var x: c_longlong = ((3 as c_longlong) << shl) << shl;
    var y: c_longlong = ((5 as c_longlong) << shl) << shl;
    var z: c_longlong = foo(x, y);
    var expv: c_longlong = ((8 as c_longlong) << shl) << shl;
    if (z != expv) {
        abort();
    }
    return 0;
}
