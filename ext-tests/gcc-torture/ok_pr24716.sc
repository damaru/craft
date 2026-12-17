// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr24716.c
// tags: portable c89 needs-libc
// c-note: do-while loops become while (true) with the condition tested
// c-note: at the end before break. Comma expressions in the C bodies
// c-note: are sequenced into separate statements. Link never changes
// c-note: and is a const array; W is a var global so its accesses are
// c-note: in unsafe blocks. Array indices are converted with as usize.
extern "C" {
    fn abort() -> void;
}
const Link: [1]i32 = [-1];
var W: [1]i32 = [2];
fn f(var k: i32, var p: i32) -> i32 {
    var pdest: i32 = 0;
    var j: i32 = 0;
    var d1361: i32 = 0;
    while (true) {
        if (pdest > 2) {
            while (true) {
                j -= 1;
                pdest += 1;
                if (!(j > 2)) {
                    break;
                }
            }
        }
        if (j == 1) {
            break;
        }
        while (pdest > p) {
            if (j == p) {
                pdest += 1;
            }
        }
        while (true) {
            unsafe {
                d1361 = W[k as usize];
            }
            while (true) {
                if (d1361 != 0) {
                    pdest = 1;
                    unsafe {
                        W[k as usize] = 0;
                    }
                    d1361 = 0;
                }
                if (!(p < 1)) {
                    break;
                }
            }
            if (!(k > 0)) {
                break;
            }
        }
        while (true) {
            p = 0;
            k = Link[k as usize];
            while (p < j) {
                if (k != -1) {
                    pdest += 1;
                    p += 1;
                }
            }
            if (!(k != -1)) {
                break;
            }
        }
        j = 1;
    }
    return pdest;
}
fn main() -> i32 {
    if (f(0, 2) == 0) {
        abort();
    }
    return 0;
}
