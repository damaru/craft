// expect: E000 line 9
// expect: E000 line 13
// q: Q67
// ISS-655 / Q67: a null pointer constant macro `((void *)0)` is not an integer
// constant expression and must stay untranslated rather than becoming `0`.
use m = cinclude("null_macro.h");

fn bad_val() -> c_int {
    return m.MY_NULL;
}

fn bad_use() -> c_int {
    var x: c_int = m.MY_NULL;
    return x;
}
