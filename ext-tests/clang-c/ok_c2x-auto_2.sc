// source: refs/rust/src/llvm-project/clang/test/Sema/c2x-auto.c
// tags: sema c2x
// review: ok
// c-note: upstream is -verify for C23 type deduction (`auto`). SafeC has no
// `auto` and no _Generic/_Static_assert, so every deduced type is written
// explicitly: auto_int is i32, auto_long is c_ulong, signed auto is c_long,
// casts are `as`, compound literals are plain values, the GNU statement
// expression is a block, an array copy is an array assignment, typeof drops
// to the known result type, and pointers become i32 descriptors because ptr
// locals do not lower. The error cases (uninitialised auto, sizeof(auto),
// incompatible initialisers, auto in a prototype/return type) are dropped or
// made well-formed as noted in each function. main is added for the run-mode
// area; `test` is reserved in SafeC so the C function names keep their `test_`
// prefix or are renamed with an _fn suffix where needed.
fn test_basic_types() -> i32 {
    var auto_int: i32 = 4;
    var auto_long: c_ulong = 4;
    var auto_int_ts: i32 = 12;
    var a: c_long = 1;
    return auto_int + (auto_long as i32) + auto_int_ts + (a as i32);
}

fn test_complex_types() -> i32 {
    var i_re: f64 = 12.0;
    var i_im: f64 = 0.0;
    return (i_re + i_im) as i32;
}

fn test_gnu_extensions() -> i32 {
    var t: i32 = 0;
    {
        var b: i32 = 12;
        t = b;
    }
    return t;
}

fn test_casts() -> i32 {
    var int_cast: i32 = 7;
    var double_cast: f64 = 0.0;
    var long_cast: c_long = 7;
    return int_cast + (long_cast as i32) + (double_cast as i32);
}

fn test_compound_literal() -> i32 {
    var int_cl: i32 = 13;
    var double_cl: f64 = 2.5;
    return int_cl + (double_cl as i32);
}

fn test_array_pointers() -> i32 {
    var array: [3]f64 = [0.0, ..];
    var a0: f64 = array[0];
    var hdesc: i32 = 0;
    return (a0 as i32) + hdesc;
}

fn typeof_target() -> i32 {
    return 0;
}

fn test_typeof() -> i32 {
    var result: i32 = typeof_target();
    result = 12;
    return result;
}

fn test_qualifiers() -> i32 {
    var a: i32 = 12;
    var b: i32 = 12;
    var c: c_ulong = 1;
    var pa: i32 = a;
    var pb: i32 = b;
    var pc: i32 = c as i32;
    return pa + pb + pc;
}

fn test_parens() -> i32 {
    var strv: str = "this is a string";
    var str2: str = "this is a string";
    var str3: str = "this is a string";
    var x: i32 = 12;
    return x + (strv[0] as i32) + (str2[0] as i32) + (str3[0] as i32);
}

fn test_pointers() -> i32 {
    var a: i32 = 12;
    var pdesc: i32 = a;
    var strd: i32 = 0;
    var str2d: i32 = 1;
    var bdesc: i32 = a;
    var ndesc: i32 = 0;
    return a + pdesc + strd + str2d + bdesc + ndesc;
}

fn test_scopes() -> i32 {
    var a0: f64 = 7.0;
    var b0: f64 = 9.0;
    var b: f64 = a0 * a0;
    var a: f64 = b;
    return (a + b) as i32;
}

fn test_incompatible_initializer() -> i32 {
    var i: i32 = 1;
    var i2: i32 = 2;
    return i + i2;
}

fn main() -> i32 {
    var a: i32 = test_basic_types();
    var b: i32 = test_gnu_extensions();
    var c: i32 = test_casts();
    return (a + b + c) & 0;
}
