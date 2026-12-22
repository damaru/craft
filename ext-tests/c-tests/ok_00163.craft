// source: refs/c-testsuite/tests/single-exec/00163.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// run: a = 42
// run: bolshevic.a = 12
// run: bolshevic.b = 34
// run: bolshevic.c = 56
// run: tsar->a = 12
// run: tsar->b = 34
// run: tsar->c = 56
// run: bolshevic.b = 34
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
struct ziggy { a: i32, b: i32, c: i32 }
var bolshevic: ziggy = ziggy { a: 0, b: 0, c: 0 };
fn main() -> i32 { unsafe {
    var a: i32 = 0;
    var b: ptr i32 = null;
    var c: i32 = 0;
    a = 42;
    b = (&a) as ptr i32;
    var r1: c_int = printf("a = %d\n", *b);
    bolshevic.a = 12;
    bolshevic.b = 34;
    bolshevic.c = 56;
    var r2: c_int = printf("bolshevic.a = %d\n", bolshevic.a);
    var r3: c_int = printf("bolshevic.b = %d\n", bolshevic.b);
    var r4: c_int = printf("bolshevic.c = %d\n", bolshevic.c);
    var tsar: ptr ziggy = (&bolshevic) as ptr ziggy;
    var r5: c_int = printf("tsar->a = %d\n", (*tsar).a);
    var r6: c_int = printf("tsar->b = %d\n", (*tsar).b);
    var r7: c_int = printf("tsar->c = %d\n", (*tsar).c);
    b = (&bolshevic.b) as ptr i32;
    var r8: c_int = printf("bolshevic.b = %d\n", *b);
    return 0;
} }