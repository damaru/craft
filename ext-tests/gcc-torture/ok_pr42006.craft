// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr42006.c
// tags: portable c89 needs-libc
// c-note: func_4's parameter is assigned by the for init/update, so
// c-note: it is a var parameter; count++ used as a value is
// c-note: sequenced explicitly (old value tested, then increment).
extern "C" {
    fn abort() -> void;
}
fn my_add(si1: c_uint, si2: c_uint) -> c_uint {
    if (si1 > ((50 as c_uint) - si2)) {
        return si1;
    }
    return si1 + si2;
}
fn my_shift(left: c_uint, right: c_uint) -> c_uint {
    if (right > (100 as c_uint)) {
        return left;
    }
    return left >> right;
}
fn func_4(var p_6: c_uint) -> i32 {
    var count: i32 = 0;
    for (p_6 = 1; p_6 < (3 as c_uint); p_6 = my_add(p_6, 1)) {
        var old: i32 = count;
        count += 1;
        if (old > 1) {
            abort();
        }
        if (my_shift(p_6, p_6) != (0 as c_uint)) {
            return 0;
        }
    }
    return 0;
}
fn main() -> i32 {
    func_4(0);
    return 0;
}
