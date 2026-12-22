// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/regs-arg-size.c
// tags: portable c89 gcc-ext needs-libc
// c-note: size_t/wchar_t typedefs are renamed size_t_c/wchar_t_c
// c-note: (prelude names); the wide literals L"%s%.*d" and
// c-note: L"%.2d/%.2d/%.2d" are spelled as c_ushort arrays; the
// c-note: unused i/ctloclen declarations are dropped, width starts
// c-note: at 0, and the fall-off end returns 0. &s[count] is spelled
// c-note: with pointer arithmetic in unsafe.
type size_t_c = c_ulong;
type wchar_t_c = c_ushort;
var foo: i32 = 0;
extern "C" {
    fn swprintf(s: ptr wchar_t_c, maxlen: size_t_c, fmt: ptr const wchar_t_c, ...) -> i32;
}
struct tm { tm_mday: i32, tm_mon: i32, tm_year: i32 }
fn __strftime(s: ptr wchar_t_c, maxsize: size_t_c, format: ptr const wchar_t_c, tim_p: ptr tm) -> size_t_c {
    var count: size_t_c = 0;
    var len: i32 = 0;
    var width: c_ulong = 0;
    var fmt1: [7]wchar_t_c = [37, 115, 37, 46, 42, 100, 0];
    var fmt2: [15]wchar_t_c = [37, 46, 50, 100, 47, 37, 46, 50, 100, 47, 37, 46, 50, 100, 0];
    var dash: [2]c_char = ['-' as c_char, 0 as c_char];
    var sp: ptr wchar_t_c = null;
    var has_foo: bool = false;
    unsafe {
        has_foo = foo != 0;
        sp = s + (count as usize);
    }
    if (has_foo) {
        len = swprintf(sp, maxsize, (&fmt1[0]) as ptr const wchar_t_c, (&dash[0]) as ptr c_char, width, 0);
        if (count >= maxsize) {
            return 0 as size_t_c;
        }
    } else {
        len = swprintf(sp, maxsize - count, (&fmt2[0]) as ptr const wchar_t_c, 42, 99, 0);
        if (count >= maxsize) {
            return 0 as size_t_c;
        }
    }
    return 0 as size_t_c;
}
