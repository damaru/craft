// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr103513.c
// tags: portable c89
// c-note: c < 2 is a bool converted with as i32 for the xor; !a is
// c-note: spelled av2 == 0 and converted back.
var a: i32 = 0;
fn b(c: i32) -> void {
    var d: i32 = 3;
    var lt: bool = c < 2;
    d = d ^ (lt as i32);
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    if ((d < 3) && (av != 0)) {
        while (true) {
            var av2: i32 = 0;
            unsafe {
                av2 = a;
            }
            var na: i32 = 0;
            if (av2 == 0) {
                na = 1;
            } else {
                na = 0;
            }
            b(na);
        }
    }
}
