// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr36339.c
// tags: portable c89 needs-libc gcc-ext
// c-note: my_uintptr_t spells c_ulong directly and the noinline
// c-note: attributes are dropped. The (char *) cast up by one byte
// c-note: and back is done on ptr c_char inside unsafe; the integer
// c-note: to pointer cast in check_a is inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn check_a(tagged_ptr: c_ulong) -> i32 {
    var addr: c_ulong = tagged_ptr - (1 as c_ulong);
    var hp: ptr c_ulong = null;
    unsafe {
        hp = addr as ptr c_ulong;
    }
    var v0: c_ulong = 0 as c_ulong;
    var v1: c_ulong = 0 as c_ulong;
    unsafe {
        v0 = hp[0 as usize];
        v1 = hp[1 as usize];
    }
    if (v0 == (42 as c_ulong) && v1 == (0 as c_ulong)) {
        return 0;
    }
    return -1;
}
fn try_a(x: c_ulong) -> i32 {
    var heap: [2]c_ulong = [0, ..];
    var hp: ptr c_ulong = (&heap[0 as usize]) as ptr c_ulong;
    unsafe {
        hp[0 as usize] = x;
        hp[1 as usize] = 0 as c_ulong;
    }
    var tagged: c_ulong = 0 as c_ulong;
    unsafe {
        var cp: ptr c_char = hp as ptr c_char;
        cp = cp + 1;
        tagged = cp as c_ulong;
    }
    return check_a(tagged);
}
fn main() -> i32 {
    if (try_a(42 as c_ulong) < 0) {
        abort();
    }
    return 0;
}
