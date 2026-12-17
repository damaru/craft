// source: refs/tinycc/tests/tests2/102_alignas.c
// tags: portable c99 needs-libc needs-cpp
// run: 102_alignas.c:4: warning: type defaults to int
// run: 1 1 1 1
// c-note: _Alignas(N) on variables becomes pragma(align(N)) on a
// c-note: type alias (the only placement SafeC accepts), including
// c-note: _Alignas(double) as align(8) and _Alignas(int) as align(4).
// c-note: Implicit-int i3 becomes i32, global i8 is renamed i8g
// c-note: (prelude type name), and the alignof macro is spelled
// c-note: alignof(typeof(...)). The #if 0 block stays dropped.
use io = cinclude("stdio.h");
pragma(align(16))
type ai16 = i32;
pragma(align(16))
type av16 = ptr void;
pragma(align(8))
type ai8 = i32;
pragma(align(4))
type ai4 = i32;
var i1: ai16 = 0;
var i2: ai16 = 0;
var p2: av16 = null;
var i3: ai16 = 0;
var i4: ai8 = 0;
var i5: ai4 = 0;
var i8g: ai16 = 0;
fn main() -> i32 {
    io.printf("%d %d %d %d\n", (alignof(typeof(i1)) == (16 as usize)) as i32, (alignof(typeof(i4)) == alignof(f64)) as i32, (alignof(typeof(i5)) == alignof(i32)) as i32, (alignof(typeof(i8g)) == (16 as usize)) as i32);
    return 0;
}
