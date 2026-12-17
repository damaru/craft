// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/zero-struct-2.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the empty struct typedefs keep their names as SafeC struct
// c-note: types; the uninitialised local raw_lock is zero-initialised
// c-note: with g {}. ii is a var global incremented inside unsafe.
// c-note: The compound-literal construction becomes a struct literal.
struct raw_spinlock_t { }
struct spinlock_t { raw_lock: raw_spinlock_t }
var ii: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn one_raw_spinlock() -> raw_spinlock_t {
    var raw_lock: raw_spinlock_t = raw_spinlock_t {};
    unsafe {
        ii += 1;
    }
    return raw_lock;
}
fn main() -> i32 {
    var lock: spinlock_t = spinlock_t { raw_lock: one_raw_spinlock() };
    unsafe {
        if (ii != 1) {
            abort();
        }
    }
    return 0;
}
