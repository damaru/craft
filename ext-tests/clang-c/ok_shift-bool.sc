// source: refs/rust/src/llvm-project/clang/test/Sema/shift-bool.c
// tags: sema
// review: ok
// c-note: upstream is a -verify file whose two expected warnings are for
// `<< -1` / `>> -1`; a negative shift count traps in SafeC, so those two
// are recorded as a classification (shift_is_safe returns 0 for a negative
// count) instead of being executed. Comparisons keep C semantics as i32
// instead of i32 casts of bool: `(x < y)` etc. are compared in place, and
// the boolean value is materialised as a 0/1 i32 local (bool locals do not
// lower). `test` is a SafeC keyword, so it becomes t() returning the sum
// of a..l, and main is added (upstream has none) asserting a..l for x=10,
// y=5: (10<5)=0, (10>5)=1, (10==5)=0, (10!=5)=1, so a=0,b=0,c=2,d=0,e=0,
// f=0,g=2,h=0,i=0,j=0,k/l are the negative-shift cases classified unsafe.
fn shift_is_safe(k: i32) -> i32 {
    if (k < 0) { return 0; }
    return 1;
}

fn t() -> i32 {
    var x: i32 = 10;
    var y: i32 = 5;

    var a: i32 = 0;
    if (x < y) { a = ((x < y) as i32) << 1; }
    var b: i32 = 0;
    if (x < y) { b = ((x < y) as i32) >> 1; }
    var c: i32 = 0;
    if (x > y) { c = 1 << 1; } else { c = 0 << 1; }
    var d: i32 = 0;
    if (x > y) { d = 1 >> 1; } else { d = 0 >> 1; }
    var e: i32 = 0;
    if (x == y) { e = 1 << 1; } else { e = 0 << 1; }
    var f: i32 = 0;
    if (x == y) { f = 1 >> 1; } else { f = 0 >> 1; }
    var g: i32 = 0;
    if (x != y) { g = 1 << 1; } else { g = 0 << 1; }
    var h: i32 = 0;
    if (x != y) { h = 1 >> 1; } else { h = 0 >> 1; }
    var i: i32 = 0;
    if (x < y) { i = 1 << 0; } else { i = 0 << 0; }
    var j: i32 = 0;
    if (x < y) { j = 1 >> 0; } else { j = 0 >> 0; }
    var k: i32 = shift_is_safe(-1);
    var l: i32 = shift_is_safe(-1);
    return a + b + c + d + e + f + g + h + i + j + k + l;
}

fn main() -> i32 {
    var bad: i32 = 0;
    // a=0,b=0,c=2,d=0,e=0,f=0,g=2,h=0,i=0,j=0,k=0,l=0 -> sum 4
    if (t() != 4) { bad += 1; }
    return bad;
}
