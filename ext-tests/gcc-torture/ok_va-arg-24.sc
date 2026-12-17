// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-24.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the TCASE/token-pasting macros are expanded by hand into
// c-note: plain varargs0..varargs9 fns (STR names become const
// c-note: c_char arrays); va_arg has no SafeC equivalent, so each
// c-note: varargsN takes its N+1 named ints (q0 .. qN) and the
// c-note: remaining ints up to 10 as explicit trailing parameters
// c-note: (every TEST call passes 0 .. 10), filling n[11] in order
// c-note: as the C vecinit plus va_arg loop did. printf comes from
// c-note: cinclude stdio.h; the static errors becomes a var
// c-note: global accessed inside unsafe.
use io = cinclude("stdio.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var errors: i32 = 0;
const fmt_str: str = " %s: n[%d] = %d expected %d\n";
fn verify(tcase: ptr const c_char, n: ptr i32) -> void {
    var np: ptr i32 = n;
    for (var i: i32 = 0; i <= 10; i += 1) {
        var nv: i32 = 0;
        unsafe {
            nv = *np;
            np = np + 1;
        }
        if (nv != i) {
            unsafe {
                io.printf(raw_ptr(fmt_str) as ptr const c_char, tcase, i as c_int, nv as c_int, i as c_int);
                errors += 1;
            }
        }
    }
    return;
}
const name0: [9]c_char = ['v' as c_char, 'a' as c_char, 'r' as c_char, 'a' as c_char, 'r' as c_char, 'g' as c_char, 's' as c_char, '0' as c_char, 0 as c_char];
const name1: [9]c_char = ['v' as c_char, 'a' as c_char, 'r' as c_char, 'a' as c_char, 'r' as c_char, 'g' as c_char, 's' as c_char, '1' as c_char, 0 as c_char];
const name2: [9]c_char = ['v' as c_char, 'a' as c_char, 'r' as c_char, 'a' as c_char, 'r' as c_char, 'g' as c_char, 's' as c_char, '2' as c_char, 0 as c_char];
const name3: [9]c_char = ['v' as c_char, 'a' as c_char, 'r' as c_char, 'a' as c_char, 'r' as c_char, 'g' as c_char, 's' as c_char, '3' as c_char, 0 as c_char];
const name4: [9]c_char = ['v' as c_char, 'a' as c_char, 'r' as c_char, 'a' as c_char, 'r' as c_char, 'g' as c_char, 's' as c_char, '4' as c_char, 0 as c_char];
const name5: [9]c_char = ['v' as c_char, 'a' as c_char, 'r' as c_char, 'a' as c_char, 'r' as c_char, 'g' as c_char, 's' as c_char, '5' as c_char, 0 as c_char];
const name6: [9]c_char = ['v' as c_char, 'a' as c_char, 'r' as c_char, 'a' as c_char, 'r' as c_char, 'g' as c_char, 's' as c_char, '6' as c_char, 0 as c_char];
const name7: [9]c_char = ['v' as c_char, 'a' as c_char, 'r' as c_char, 'a' as c_char, 'r' as c_char, 'g' as c_char, 's' as c_char, '7' as c_char, 0 as c_char];
const name8: [9]c_char = ['v' as c_char, 'a' as c_char, 'r' as c_char, 'a' as c_char, 'r' as c_char, 'g' as c_char, 's' as c_char, '8' as c_char, 0 as c_char];
const name9: [9]c_char = ['v' as c_char, 'a' as c_char, 'r' as c_char, 'a' as c_char, 'r' as c_char, 'g' as c_char, 's' as c_char, '9' as c_char, 0 as c_char];
fn varargs0(q0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32) -> void {
    var n: [11]i32 = [0, ..];
    n[0] = q0;
    n[1] = v1;
    n[2] = v2;
    n[3] = v3;
    n[4] = v4;
    n[5] = v5;
    n[6] = v6;
    n[7] = v7;
    n[8] = v8;
    n[9] = v9;
    n[10] = v10;
    verify((&name0[0]) as ptr const c_char, (&n[0]) as ptr i32);
    return;
}
fn varargs1(q0: i32, q1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32) -> void {
    var n: [11]i32 = [0, ..];
    n[0] = q0;
    n[1] = q1;
    n[2] = v2;
    n[3] = v3;
    n[4] = v4;
    n[5] = v5;
    n[6] = v6;
    n[7] = v7;
    n[8] = v8;
    n[9] = v9;
    n[10] = v10;
    verify((&name1[0]) as ptr const c_char, (&n[0]) as ptr i32);
    return;
}
fn varargs2(q0: i32, q1: i32, q2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32) -> void {
    var n: [11]i32 = [0, ..];
    n[0] = q0;
    n[1] = q1;
    n[2] = q2;
    n[3] = v3;
    n[4] = v4;
    n[5] = v5;
    n[6] = v6;
    n[7] = v7;
    n[8] = v8;
    n[9] = v9;
    n[10] = v10;
    verify((&name2[0]) as ptr const c_char, (&n[0]) as ptr i32);
    return;
}
fn varargs3(q0: i32, q1: i32, q2: i32, q3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32) -> void {
    var n: [11]i32 = [0, ..];
    n[0] = q0;
    n[1] = q1;
    n[2] = q2;
    n[3] = q3;
    n[4] = v4;
    n[5] = v5;
    n[6] = v6;
    n[7] = v7;
    n[8] = v8;
    n[9] = v9;
    n[10] = v10;
    verify((&name3[0]) as ptr const c_char, (&n[0]) as ptr i32);
    return;
}
fn varargs4(q0: i32, q1: i32, q2: i32, q3: i32, q4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32) -> void {
    var n: [11]i32 = [0, ..];
    n[0] = q0;
    n[1] = q1;
    n[2] = q2;
    n[3] = q3;
    n[4] = q4;
    n[5] = v5;
    n[6] = v6;
    n[7] = v7;
    n[8] = v8;
    n[9] = v9;
    n[10] = v10;
    verify((&name4[0]) as ptr const c_char, (&n[0]) as ptr i32);
    return;
}
fn varargs5(q0: i32, q1: i32, q2: i32, q3: i32, q4: i32, q5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32) -> void {
    var n: [11]i32 = [0, ..];
    n[0] = q0;
    n[1] = q1;
    n[2] = q2;
    n[3] = q3;
    n[4] = q4;
    n[5] = q5;
    n[6] = v6;
    n[7] = v7;
    n[8] = v8;
    n[9] = v9;
    n[10] = v10;
    verify((&name5[0]) as ptr const c_char, (&n[0]) as ptr i32);
    return;
}
fn varargs6(q0: i32, q1: i32, q2: i32, q3: i32, q4: i32, q5: i32, q6: i32, v7: i32, v8: i32, v9: i32, v10: i32) -> void {
    var n: [11]i32 = [0, ..];
    n[0] = q0;
    n[1] = q1;
    n[2] = q2;
    n[3] = q3;
    n[4] = q4;
    n[5] = q5;
    n[6] = q6;
    n[7] = v7;
    n[8] = v8;
    n[9] = v9;
    n[10] = v10;
    verify((&name6[0]) as ptr const c_char, (&n[0]) as ptr i32);
    return;
}
fn varargs7(q0: i32, q1: i32, q2: i32, q3: i32, q4: i32, q5: i32, q6: i32, q7: i32, v8: i32, v9: i32, v10: i32) -> void {
    var n: [11]i32 = [0, ..];
    n[0] = q0;
    n[1] = q1;
    n[2] = q2;
    n[3] = q3;
    n[4] = q4;
    n[5] = q5;
    n[6] = q6;
    n[7] = q7;
    n[8] = v8;
    n[9] = v9;
    n[10] = v10;
    verify((&name7[0]) as ptr const c_char, (&n[0]) as ptr i32);
    return;
}
fn varargs8(q0: i32, q1: i32, q2: i32, q3: i32, q4: i32, q5: i32, q6: i32, q7: i32, q8: i32, v9: i32, v10: i32) -> void {
    var n: [11]i32 = [0, ..];
    n[0] = q0;
    n[1] = q1;
    n[2] = q2;
    n[3] = q3;
    n[4] = q4;
    n[5] = q5;
    n[6] = q6;
    n[7] = q7;
    n[8] = q8;
    n[9] = v9;
    n[10] = v10;
    verify((&name8[0]) as ptr const c_char, (&n[0]) as ptr i32);
    return;
}
fn varargs9(q0: i32, q1: i32, q2: i32, q3: i32, q4: i32, q5: i32, q6: i32, q7: i32, q8: i32, q9: i32, v10: i32) -> void {
    var n: [11]i32 = [0, ..];
    n[0] = q0;
    n[1] = q1;
    n[2] = q2;
    n[3] = q3;
    n[4] = q4;
    n[5] = q5;
    n[6] = q6;
    n[7] = q7;
    n[8] = q8;
    n[9] = q9;
    n[10] = v10;
    verify((&name9[0]) as ptr const c_char, (&n[0]) as ptr i32);
    return;
}
fn main() -> i32 {
    varargs0(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    varargs1(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    varargs2(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    varargs3(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    varargs4(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    varargs5(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    varargs6(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    varargs7(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    varargs8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    varargs9(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    unsafe {
        if (errors != 0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
