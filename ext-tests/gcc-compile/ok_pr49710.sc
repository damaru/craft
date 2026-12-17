// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr49710.c
// tags: portable c89
// c-note: the forward baz prototype is dropped (its definition
// c-note: follows below; SafeC has no forward declarations).
// c-note: while (b) for (; c; c = 0); is sequenced with re-reads
// c-note: of the var globals inside unsafe; the d loop
// c-note: (for d = 18; d != 18) never enters its body in C and is
// c-note: kept in that shape on a copied d.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
fn foo(x: ptr i32) -> void {
    unsafe {
        c = 0;
    }
    while (true) {
        var xv: i32 = 0;
        unsafe {
            xv = *x;
        }
        if (xv != 0) {
            break;
        }
        var again: bool = true;
        while (again) {
            var bb: i32 = 0;
            unsafe {
                bb = b;
            }
            if (bb == 0) {
                again = false;
            } else {
                unsafe {
                    var cv: i32 = c;
                    while (cv != 0) {
                        c = 0;
                        cv = 0;
                    }
                }
            }
        }
        var dd2: i32 = 18;
        unsafe {
            d = dd2;
        }
        while (dd2 != 18) {
            var cv2: i32 = 0;
            unsafe {
                cv2 = c;
            }
            if (cv2 != 0) {
                foo(x);
                return;
            }
            dd2 += 1;
            unsafe {
                d = dd2;
            }
        }
    }
}
fn bar() -> void {
    var np: ptr i32 = null;
    foo(np);
    foo(np);
    while (true) { }
}
fn baz() -> void {
    var done: bool = false;
    while (done == false) {
        var av: i32 = 0;
        unsafe {
            av = a;
        }
        if (av == 0) {
            done = true;
        } else {
            bar();
        }
    }
}
