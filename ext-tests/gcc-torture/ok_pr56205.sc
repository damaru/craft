// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr56205.c
// tags: portable c99 needs-libc gcc-ext
// c-note: va_list/va_start/va_arg forwarding has no SafeC equivalent;
// c-note: the chain is concretized to explicit parameters carrying
// c-note: exactly the arguments of the single main call
// c-note: f4(0, "baz", "foo", 12.0, 26), in va_arg consumption order.
// c-note: __builtin_strcmp becomes an extern strcmp; calls in f3 are
// c-note: sequenced (++a before f1). globals a/b/c are renamed
// c-note: ga_g/gb_g/gc_arr and accessed inside unsafe. The empty asm
// c-note: volatile barriers are dropped.
var ga_g: i32 = 0;
var gb_g: i32 = 0;
var gc_arr: [128]c_char = [0 as c_char, ..];
extern "C" {
    fn abort() -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
fn f1(fmt: ptr const c_char, s1a: ptr const c_char, i1a: i32, s2a: ptr const c_char) -> void {
    var efmt: [9]c_char = ['%' as c_char, 's' as c_char, ' ' as c_char, '%' as c_char, 'd' as c_char, ' ' as c_char, '%' as c_char, 's' as c_char, 0 as c_char];
    var efoo: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0 as c_char];
    var ebar: [4]c_char = ['b' as c_char, 'a' as c_char, 'r' as c_char, 0 as c_char];
    if (strcmp(fmt, (&efmt[0]) as ptr const c_char) != 0 || strcmp(s1a, (&efoo[0]) as ptr const c_char) != 0 || i1a != 1 || strcmp(s2a, (&ebar[0]) as ptr const c_char) != 0) {
        abort();
    }
}
fn f2(fmt: ptr const c_char, a1arg: ptr const c_char, d1arg: f64, i2arg: i32) -> void {
    var ebaz: [4]c_char = ['b' as c_char, 'a' as c_char, 'z' as c_char, 0 as c_char];
    var efoo2: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0 as c_char];
    if (strcmp(fmt, (&ebaz[0]) as ptr const c_char) != 0 || strcmp(a1arg, (&efoo2[0]) as ptr const c_char) != 0 || d1arg != 12.0 || i2arg != 26) {
        abort();
    }
}
fn f3(x: i32, y: ptr const c_char, a1arg: ptr const c_char, d1arg: f64, i2arg: i32) -> void {
    var efmt3: [9]c_char = ['%' as c_char, 's' as c_char, ' ' as c_char, '%' as c_char, 'd' as c_char, ' ' as c_char, '%' as c_char, 's' as c_char, 0 as c_char];
    var emptyarr: [1]c_char = [0 as c_char];
    var fooarr: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0 as c_char];
    var bararr: [4]c_char = ['b' as c_char, 'a' as c_char, 'r' as c_char, 0 as c_char];
    var ynonnull: bool = false;
    var yfirst: c_char = 0 as c_char;
    if (y != null) {
        ynonnull = true;
        unsafe {
            yfirst = *y;
        }
    }
    var sarg1: ptr const c_char = if (x != 0) { (&emptyarr[0]) as ptr const c_char } else { (&fooarr[0]) as ptr const c_char };
    unsafe {
        ga_g = ga_g + 1;
    }
    var newa: i32 = 0;
    unsafe {
        newa = ga_g;
    }
    var sarg2: ptr const c_char = if (ynonnull && (yfirst != (0 as c_char))) { (&bararr[0]) as ptr const c_char } else { (&emptyarr[0]) as ptr const c_char };
    f1((&efmt3[0]) as ptr const c_char, sarg1, newa, sarg2);
    if (ynonnull && (yfirst != (0 as c_char))) {
        f2(y, a1arg, d1arg, i2arg);
    }
}
fn f4(x: i32, y: ptr const c_char, a1arg: ptr const c_char, d1arg: f64, i2arg: i32) -> void {
    unsafe {
        if (x == 0 && gc_arr[0] == (0 as c_char)) {
            gb_g = gb_g + 1;
        }
    }
    f3(x, y, a1arg, d1arg, i2arg);
}
fn main() -> i32 {
    var bazarr: [4]c_char = ['b' as c_char, 'a' as c_char, 'z' as c_char, 0 as c_char];
    var fooarr2: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0 as c_char];
    f4(0, (&bazarr[0]) as ptr const c_char, (&fooarr2[0]) as ptr const c_char, 12.0, 26);
    var av: i32 = 0;
    var bv: i32 = 0;
    unsafe {
        av = ga_g;
        bv = gb_g;
    }
    if (av != 1 || bv != 1) {
        abort();
    }
    return 0;
}
