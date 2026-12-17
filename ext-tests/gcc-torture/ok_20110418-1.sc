// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20110418-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: noinline dropped. uint64_t maps to c_ulonglong. (unsigned)(-1) mask and
// c-note: 1<<32 are built from u64 consts cast to c_ulonglong (large literals and
// c-note: constant shifts are rejected in narrower contexts). __builtin_abort
// c-note: becomes abort. *a access is in unsafe via a local copy.
type uint64_t = c_ulonglong;
extern "C" {
    fn abort() -> void;
}
fn f(a: ptr uint64_t, aa: uint64_t) -> void {
    var ap: ptr uint64_t = a;
    var new_value: uint64_t = aa;
    const m32: u64 = 0xffffffff;
    const p32: u64 = 0x100000000;
    var mask: uint64_t = m32 as uint64_t;
    unsafe {
        var old_value: uint64_t = *ap;
        var tmp: uint64_t = old_value & mask;
        new_value = new_value & mask;
        if (tmp > new_value) {
            new_value += p32 as uint64_t;
        }
        new_value += old_value & ~mask;
        *ap = new_value;
    }
    return;
}
fn main() -> i32 {
    const v1: u64 = 0x100000001;
    const m32: u64 = 0xffffffff;
    var value: uint64_t = v1 as uint64_t;
    var old_value: uint64_t = value;
    var new_value: uint64_t = (value + (1 as uint64_t)) & (m32 as uint64_t);
    f((&value) as ptr uint64_t, new_value);
    if (value != old_value + (1 as uint64_t)) {
        abort();
    }
    return 0;
}
