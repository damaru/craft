// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20080604-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline dropped. Local struct variable bar renamed barv. The string
// c-note: literal becomes the named str const ok_str via raw_ptr. Pointer +1/-1
// c-note: and field through pointer are in unsafe; global x accesses in unsafe.
struct barstruct { some_string: ptr const c_char }
var x: barstruct = barstruct { some_string: null };
const ok_str: str = "Everything OK";
extern "C" {
    fn abort() -> void;
}
fn foo() -> void {
    unsafe {
        if (x.some_string == null) {
            abort();
        }
    }
    return;
}
fn baz(b: i32) -> void {
    var barv: barstruct = barstruct { some_string: null };
    var barptr: ptr barstruct = null;
    if (b != 0) {
        barptr = (&barv) as ptr barstruct;
    } else {
        unsafe {
            var xp: ptr barstruct = (&x) as ptr barstruct;
            barptr = xp + 1;
            barptr = barptr - 1;
        }
    }
    unsafe {
        (*barptr).some_string = raw_ptr(ok_str) as ptr const c_char;
    }
    foo();
    unsafe {
        (*barptr).some_string = raw_ptr(ok_str) as ptr const c_char;
    }
    return;
}
fn main() -> i32 {
    unsafe {
        x.some_string = null;
    }
    baz(0);
    unsafe {
        if (x.some_string == null) {
            abort();
        }
    }
    return 0;
}
