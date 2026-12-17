// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr59229.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memcmp/memcpy/memset become the libc
// c-note: functions of the same names declared in an extern "C"
// c-note: block (they are not in c99.sc). String literals become
// c-note: c_char arrays passed as (&arr[0]) as ptr(const) c_char
// c-note: / ptr const void. ptr parameters are read through local
// c-note: copies in unsafe. The noinline/noclone attributes are
// c-note: dropped and __builtin_abort is abort.
extern "C" {
    fn abort() -> void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
    fn memcpy(dst: ptr void, src: ptr const void, n: usize) -> ptr void;
    fn memset(dst: ptr void, c: c_int, n: usize) -> ptr void;
}
var i: i32 = 0;
fn bar(p: ptr c_char) -> void {
    unsafe {
        var pp: ptr c_char = p;
        if (i < 1 || i > 6) {
            abort();
        }
        var lit: [8]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 0];
        var nv: usize = ((i + 1) as i32) as usize;
        if (memcmp(pp as ptr const void, (&lit[0]) as ptr const void, nv) != (0 as c_int)) {
            abort();
        }
        memset(pp as ptr void, (' ' as c_int), (7 as usize));
    }
}
fn foo(p: ptr c_char, l: c_ulong) -> void {
    unsafe {
        var pp: ptr c_char = p;
        if (l < (1 as c_ulong) || l > (6 as c_ulong)) {
            return;
        }
        var buf: [7]c_char = [0, 0, 0, 0, 0, 0, 0];
        var nv: usize = ((l + (1 as c_ulong)) as c_ulong) as usize;
        memcpy((&buf[0]) as ptr void, pp as ptr const void, nv);
        bar((&buf[0]) as ptr c_char);
    }
}
fn main() -> i32 {
    var sarr: [17]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 'h' as c_char, 'i' as c_char, 'j' as c_char, 'k' as c_char, 'l' as c_char, 'm' as c_char, 'n' as c_char, 'o' as c_char, 'p' as c_char, 0];
    unsafe {
        i = 0;
        while (i < 16) {
            foo((&sarr[0]) as ptr c_char, (i as c_ulong));
            i += 1;
        }
        return 0;
    }
}
