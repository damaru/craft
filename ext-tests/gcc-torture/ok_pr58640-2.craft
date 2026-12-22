// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58640-2.c
// tags: portable c89 needs-libc
// c-note: var global accesses are in unsafe blocks in fn1 and
// c-note: main.
extern "C" {
    fn abort() -> void;
}
var a: [20]i32 = [0, ..];
var b: i32 = 0;
var c: i32 = 0;
fn fn1() -> i32 {
    unsafe {
        var dd: i32 = 0;
        var ee: i32 = 0;
        var ff: i32 = 0;
        var gg: i32 = 0;
        a[12] = 1;
        ee = 0;
        while (ee < 3) {
            dd = 0;
            while (dd < 2) {
                ff = 0;
                while (ff < 2) {
                    var gt: i32 = if (a[12] > 1) { 1 } else { 0 };
                    gg = gg ^ gt;
                    if (gg != 0) {
                        return 0;
                    }
                    if (b != 0) {
                        break;
                    }
                    ff += 1;
                }
                c = 0;
                while (c < 1) {
                    a[dd as usize] = a[((ee * 3) + 9) as usize];
                    c += 1;
                }
                dd += 1;
            }
            ee += 1;
        }
        return 0;
    }
}
fn main() -> i32 {
    fn1();
    unsafe {
        if (a[0] != 0) {
            abort();
        }
        return 0;
    }
}
