// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/postmod-1.c
// tags: portable c89 needs-cpp gcc-ext
// c-note: the MANY/MANY2 macros are expanded by hand for the 6
// c-note: arrays and 5 addends; the volatile qualifier on stop/vol
// c-note: is dropped (vol is renamed vv); the do-while becomes
// c-note: while (true) with a break on stop; globals are accessed
// c-note: in unsafe. The noinline attribute is dropped.
var array0: [16]f32 = [0.0, ..];
var array1: [16]f32 = [0.0, ..];
var array2: [16]f32 = [0.0, ..];
var array3: [16]f32 = [0.0, ..];
var array4: [16]f32 = [0.0, ..];
var array5: [16]f32 = [0.0, ..];
var counter0: f32 = 0.0;
var counter1: f32 = 0.0;
var counter2: f32 = 0.0;
var counter3: f32 = 0.0;
var counter4: f32 = 0.0;
var counter5: f32 = 0.0;
var stop_g: i32 = 1;
var vv: i32 = 0;
fn foo_fn(x: i32) -> void {
    var p0: ptr f32 = null;
    var p1: ptr f32 = null;
    var p2: ptr f32 = null;
    var p3: ptr f32 = null;
    var p4: ptr f32 = null;
    var p5: ptr f32 = null;
    unsafe {
        p0 = (&array0[x]) as ptr f32;
    }
    unsafe {
        p1 = (&array1[x]) as ptr f32;
    }
    unsafe {
        p2 = (&array2[x]) as ptr f32;
    }
    unsafe {
        p3 = (&array3[x]) as ptr f32;
    }
    unsafe {
        p4 = (&array4[x]) as ptr f32;
    }
    unsafe {
        p5 = (&array5[x]) as ptr f32;
    }
    while (true) {
        unsafe {
            counter0 = counter0 + *p0;
            p0 = p0 + 3;
        }
        unsafe {
            counter1 = counter1 + *p1;
            p1 = p1 + 3;
        }
        unsafe {
            counter2 = counter2 + *p2;
            p2 = p2 + 3;
        }
        unsafe {
            counter3 = counter3 + *p3;
            p3 = p3 + 3;
        }
        unsafe {
            counter4 = counter4 + *p4;
            p4 = p4 + 3;
        }
        unsafe {
            counter5 = counter5 + *p5;
            p5 = p5 + 3;
        }
        unsafe {
            counter0 = counter0 + p0[x];
        }
        unsafe {
            counter1 = counter1 + p1[x];
        }
        unsafe {
            counter2 = counter2 + p2[x];
        }
        unsafe {
            counter3 = counter3 + p3[x];
        }
        unsafe {
            counter4 = counter4 + p4[x];
        }
        unsafe {
            counter5 = counter5 + p5[x];
        }
        var add0: i32 = 0;
        var add1: i32 = 0;
        var add2: i32 = 0;
        var add3: i32 = 0;
        var add4: i32 = 0;
        unsafe {
            add0 = vv;
            add1 = vv;
            add2 = vv;
            add3 = vv;
            add4 = vv;
        }
        for (var i: i32 = 0; i < 10; i += 1) {
            unsafe {
                vv = vv + add0;
                vv = vv + add1;
                vv = vv + add2;
                vv = vv + add3;
                vv = vv + add4;
            }
        }
        var sv: i32 = 0;
        unsafe {
            sv = stop_g;
        }
        if (sv != 0) {
            break;
        }
    }
}
fn main() -> i32 {
    var exit_code: i32 = 0;
    unsafe {
        array0[1] = 1.0;
        array0[5] = 2.0;
    }
    unsafe {
        array1[1] = 1.0;
        array1[5] = 2.0;
    }
    unsafe {
        array2[1] = 1.0;
        array2[5] = 2.0;
    }
    unsafe {
        array3[1] = 1.0;
        array3[5] = 2.0;
    }
    unsafe {
        array4[1] = 1.0;
        array4[5] = 2.0;
    }
    unsafe {
        array5[1] = 1.0;
        array5[5] = 2.0;
    }
    foo_fn(1);
    var cv0: f32 = 0.0;
    unsafe {
        cv0 = counter0;
    }
    if (cv0 != 3.0) {
        exit_code = exit_code | 1;
    }
    var cv1: f32 = 0.0;
    unsafe {
        cv1 = counter1;
    }
    if (cv1 != 3.0) {
        exit_code = exit_code | 1;
    }
    var cv2: f32 = 0.0;
    unsafe {
        cv2 = counter2;
    }
    if (cv2 != 3.0) {
        exit_code = exit_code | 1;
    }
    var cv3: f32 = 0.0;
    unsafe {
        cv3 = counter3;
    }
    if (cv3 != 3.0) {
        exit_code = exit_code | 1;
    }
    var cv4: f32 = 0.0;
    unsafe {
        cv4 = counter4;
    }
    if (cv4 != 3.0) {
        exit_code = exit_code | 1;
    }
    var cv5: f32 = 0.0;
    unsafe {
        cv5 = counter5;
    }
    if (cv5 != 3.0) {
        exit_code = exit_code | 1;
    }
    return exit_code;
}
