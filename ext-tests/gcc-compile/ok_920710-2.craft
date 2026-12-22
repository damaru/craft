// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920710-2.c
// tags: portable c89 gcc-ext
// c-note: K&R definitions normalised; implicit-int returns become
// c-note: void (foo) and c_ulonglong (bar). The anonymous inner struct
// c-note: of union u is named ui, and the unions are uu and un. Union
// c-note: parameters are var (the bodies increment the fields). All
// c-note: union field reads and writes are sequenced inside unsafe:
// c-note: post-increment/decrement conditions save the old value and
// c-note: pre-increment/decrement conditions update before testing.
struct ui {
    h: c_uint,
    l: c_uint
}
union uu {
    i: ui,
    d: f64
}
union un {
    i: c_ulonglong,
    d: f64
}
fn foo(var x: uu) -> void {
    while (true) {
        var old_h: c_uint = 0;
        unsafe {
            old_h = x.i.h;
            x.i.h = x.i.h + 1;
        }
        if (old_h == 0) {
            break;
        }
        while (true) {
            var old_l: c_uint = 0;
            unsafe {
                old_l = x.i.l;
                x.i.l = x.i.l - 1;
            }
            if (old_l == 0) {
                break;
            }
        }
        while (true) {
            var old_d: f64 = 0.0;
            unsafe {
                old_d = x.d;
                x.d = x.d + 1.0;
            }
            if (old_d > 0.0) {
            } else {
                break;
            }
        }
    }
}
fn bar(var x: un) -> c_ulonglong {
    for (var i: i32 = 0; i < 100; i += 1) {
        while (true) {
            var xi: c_ulonglong = 0;
            unsafe {
                x.i = x.i - 1;
                xi = x.i;
            }
            if (xi == 0) {
                break;
            }
        }
        while (true) {
            var xd: f64 = 0.0;
            unsafe {
                x.d = x.d + 1.0;
                xd = x.d;
            }
            if (xd > 0.0) {
            } else {
                break;
            }
        }
    }
    unsafe {
        return x.i;
    }
}
