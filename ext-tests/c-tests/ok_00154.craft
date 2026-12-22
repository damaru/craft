// source: refs/c-testsuite/tests/single-exec/00154.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 12
// run: 34
// run: 12
// run: 34
// run: 56
// run: 78
// c-note: bloggs and jones are assigned field by field in C; the same
// values are given directly in the initialisers
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
struct fred { boris: i32, natasha: i32 }
fn main() -> i32 { unsafe {
    var bloggs: fred = fred { boris: 12, natasha: 34 };
    var r1: c_int = printf("%d\n", bloggs.boris);
    var r2: c_int = printf("%d\n", bloggs.natasha);
    var jones: [2]fred = [fred { boris: 12, natasha: 34 }, fred { boris: 56, natasha: 78 }];
    var r3: c_int = printf("%d\n", jones[0].boris);
    var r4: c_int = printf("%d\n", jones[0].natasha);
    var r5: c_int = printf("%d\n", jones[1].boris);
    var r6: c_int = printf("%d\n", jones[1].natasha);
    return 0;
} }