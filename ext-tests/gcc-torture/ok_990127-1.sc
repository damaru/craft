// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990127-1.c
// tags: portable c89 needs-libc
// c-note: all pointer assignments, comparisons and dereferences are in
// c-note: one unsafe block in main; (*pa)-- in the while condition is
// c-note: sequenced as old value test then decrement.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var a: i32 = 10;
    var b: i32 = 20;
    var c: i32 = 30;
    var pa: ptr i32 = null;
    var pb: ptr i32 = null;
    var pc: ptr i32 = null;
    var ppa: ptr ptr i32 = null;
    var ppb: ptr ptr i32 = null;
    var ppc: ptr ptr i32 = null;
    var i: i32 = 0;
    var j: i32 = 0;
    var k: i32 = 0;
    var x: i32 = 0;
    var y: i32 = 0;
    var z: i32 = 0;
    unsafe {
        pa = (&a) as ptr i32;
        pb = (&b) as ptr i32;
        pc = (&c) as ptr i32;
        ppa = (&pa) as ptr ptr i32;
        ppb = (&pb) as ptr ptr i32;
        ppc = (&pc) as ptr ptr i32;
        for (i = 0; i < 10; i += 1) {
            if (pa == ((&a) as ptr i32)) {
                pa = (&b) as ptr i32;
            } else {
                pa = (&a) as ptr i32;
            }
            while (true) {
                var old: i32 = *pa;
                *pa = old - 1;
                if (old == 0) {
                    break;
                }
                x += 1;
                if (*pa < 3) {
                    break;
                } else {
                    pa = (&b) as ptr i32;
                }
            }
            x += 1;
            pa = (&b) as ptr i32;
        }
        if ((*pa) != -5 || (*pb) != -5 || x != 43) {
            abort();
        }
    }
    exit(0);
    return 0;
}
