// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr71916.c
// tags: portable c89
// c-note: The ternary in foo is sequenced with an if and a return;
// c-note: p1 is widened to i32 for the shifts and narrowed back to
// c-note: c_short on assignment. In bar, f > h ^ c groups as
// c-note: (f > h) ^ c in C and is sequenced that way. k[i++] is
// c-note: sequenced through the old i. The uninitialised i is
// c-note: zero-initialised. All globals are accessed inside unsafe.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
var h: c_short = 0;
fn foo(p1: c_short) -> c_short {
    unsafe {
        var cond: bool = false;
        cond = (a >= 2) || ((p1 as i32) > (7 >> a));
        if (cond) {
            return p1;
        }
        return (((p1 as i32) << a) as c_short);
    }
}
fn bar() -> void {
    unsafe {
        while (true) {
            var i: i32 = 0;
            var j: [3]i32 = [0, ..];
            if (b >= 2) {
                h = d as c_short;
            } else {
                h = ((d >> b) as c_short);
            }
            var gt: i32 = ((f > (h as i32))) as i32;
            var arg: i32 = (gt ^ c);
            if (foo((arg as c_short)) != (0 as c_short)) {
                d = 0;
                while (f <= 2) {
                    var k: [2]c_char = [0, ..];
                    while (true) {
                        var oldi: i32 = i;
                        i = i + 1;
                        k[oldi as usize] = 7 as c_char;
                    }
                }
            } else {
                while (true) {
                    g = j[2];
                }
            }
            if (g != 0) {
                while (true) {
                }
            }
        }
    }
}
