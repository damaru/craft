// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001130-2.c
// tags: portable c89 needs-libc
// c-note: string literals become item-level const str values returned via
// c-note: raw_ptr(...) as ptr const c_char inside unsafe. The forward
// c-note: prototype of i960_output_ldconst is dropped by defining it first.
// c-note: switch on the var global which_alternative becomes match inside
// c-note: unsafe; a default returning null is added for exhaustiveness.
// c-note: s[0] indexing and the 's' comparison are inside unsafe.
const lit0: str = "mov\t%1,%0";
const lit2: str = "ld\t%1,%0";
const lit3: str = "st\t%1,%0";
const litfoo: str = "foo";
var which_alternative: i32 = 3;
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn i960_output_ldconst() -> ptr const c_char {
    unsafe {
        return raw_ptr(litfoo) as ptr const c_char;
    }
}
fn output_25() -> ptr const c_char {
    unsafe {
        match (which_alternative) {
            0 => { return raw_ptr(lit0) as ptr const c_char; }
            1 => { return i960_output_ldconst(); }
            2 => { return raw_ptr(lit2) as ptr const c_char; }
            3 => { return raw_ptr(lit3) as ptr const c_char; }
            default => { return null; }
        }
    }
}
fn main() -> i32 {
    var s: ptr const c_char = null;
    unsafe {
        s = output_25();
        if (s[0] != 's' as c_char) {
            abort();
        }
    }
    exit(0);
    return 0;
}
