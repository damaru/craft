// source: refs/tinycc/tests/tests2/10_pointer.c
// tags: portable c89 needs-libc
// run: a = 42
// run: bolshevic.a = 12
// run: bolshevic.b = 34
// run: bolshevic.c = 56
// run: tsar->a = 12
// run: tsar->b = 34
// run: tsar->c = 56
// run: bolshevic.b = 34
// c-note: File-scope var bolshevic is read/written and borrowed only
// c-note: inside unsafe; tsar->field is spelled (*tsar).field. The
// c-note: never-used local int c is dropped.
use io = cinclude("stdio.h");
struct ziggy { a: i32, b: i32, c: i32 }
var bolshevic: ziggy = ziggy { a: 0, b: 0, c: 0 };
fn main() -> i32 {
    var a: i32 = 42;
    var b: ptr i32 = null;
    b = (&a) as ptr i32;
    unsafe {
        io.printf("a = %d\n", *b);
    }
    unsafe {
        bolshevic.a = 12;
        bolshevic.b = 34;
        bolshevic.c = 56;
        io.printf("bolshevic.a = %d\n", bolshevic.a);
        io.printf("bolshevic.b = %d\n", bolshevic.b);
        io.printf("bolshevic.c = %d\n", bolshevic.c);
    }
    var tsar: ptr ziggy = null;
    unsafe {
        tsar = (&bolshevic) as ptr ziggy;
        io.printf("tsar->a = %d\n", (*tsar).a);
        io.printf("tsar->b = %d\n", (*tsar).b);
        io.printf("tsar->c = %d\n", (*tsar).c);
    }
    unsafe {
        b = (&bolshevic.b) as ptr i32;
        io.printf("bolshevic.b = %d\n", *b);
    }
    return 0;
}
