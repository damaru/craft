// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr30564-1.c
// tags: portable c89
// c-note: spready is a var global read inside unsafe each
// c-note: iteration. The continue-only second loop in explosion
// c-note: is spelled with the increment in the while body.
var spready: [4]i32 = [0, 1, 2, 3];
fn explosion_map(y: i32) -> void {
    var i: i32 = 0;
    while (i < 4) {
        var v: i32 = 0;
        unsafe {
            v = spready[i as usize];
        }
        if ((y * v) < 0) {
            break;
        }
        i += 1;
    }
}
fn explosion() -> void {
    var i: i32 = 0;
    explosion_map(0);
    while (i < 2) {
        i += 1;
    }
}
