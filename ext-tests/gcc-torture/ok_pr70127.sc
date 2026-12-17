// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr70127.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) dropped; the signed
// c-note: 2-bit bit-field g is a plain i32 field (values -2..1 fit,
// c-note: and layout is not observed); b++ in the loop condition is
// c-note: sequenced with the old value.
extern "C" {
    fn abort() -> void;
}
struct S { f: i32, g: i32 }
var a: [1]S = [S { f: 0, g: 0 }, ..];
var c: S = S { f: 5, g: 1 };
var d: S = S { f: 0, g: 0 };
var b: c_short = 0;
fn foo(x: i32) -> void {
    if (x != 1) {
        abort();
    }
}
fn main() -> i32 {
    unsafe {
        while (true) {
            var oldb: c_short = b;
            b = (((oldb as i32) + 1) as c_short);
            if (!(((oldb as i32)) <= 0)) {
                break;
            }
            var e: S = S { f: 1, g: 1 };
            a[0] = c;
            e = a[0];
            d = e;
        }
        foo(a[0].g);
        return 0;
    }
}
