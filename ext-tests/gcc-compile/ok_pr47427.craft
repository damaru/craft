// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr47427.c
// tags: portable c89
// c-note: goto lab (restart the outer loop without its step) is a
// c-note: labeled break from the inner loop plus a labeled continue
// c-note: of the outer while; the whole body is unsafe for the var
// c-note: globals g/h and the pointer step.
var g: ptr c_char = null;
var h: ptr c_char = null;
fn bar(x: c_uchar, y: i32) -> i32 {
    unsafe {
        outer: while (h != null) {
            g = null;
            var jumped: bool = false;
            inner: while (h != null) {
                var a: i32 = 1;
                if (h != null) {
                    if (a != 0) {
                        jumped = true;
                        break inner;
                    }
                    return y;
                }
                h = h + 1;
            }
            if (jumped) {
                continue outer;
            }
            g = h;
        }
        return x as i32;
    }
}
fn foo() -> void {
    if (bar(0, 1) != 0) {
        var r: i32 = bar(1, 0);
    }
}
