// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr48734.c
// tags: portable c89 needs-cpp
// c-note: -__INT_MAX__-1 is folded as -2147483647-1; the repeated
// c-note: statement is kept four times as in C. The comparison
// c-note: against unsigned y converts the i32 operand to c_uint.
fn foo(x: i32, y: c_uint, var z: c_uint) -> c_uint {
    var m: i32 = -2147483647 - 1;
    var a: i32 = 0;
    var au: c_uint = 0;
    var cd: bool = false;
    var cdv: c_uint = 0;
    a = if (x == m) { x } else { 0 - x };
    au = a as c_uint;
    cd = au > y;
    cdv = if (cd) { 1 as c_uint } else { 0 as c_uint };
    z = z & cdv;
    a = if (x == m) { x } else { 0 - x };
    au = a as c_uint;
    cd = au > y;
    cdv = if (cd) { 1 as c_uint } else { 0 as c_uint };
    z = z & cdv;
    a = if (x == m) { x } else { 0 - x };
    au = a as c_uint;
    cd = au > y;
    cdv = if (cd) { 1 as c_uint } else { 0 as c_uint };
    z = z & cdv;
    a = if (x == m) { x } else { 0 - x };
    au = a as c_uint;
    cd = au > y;
    cdv = if (cd) { 1 as c_uint } else { 0 as c_uint };
    z = z & cdv;
    return z;
}
