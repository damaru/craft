// source: refs/rust/src/llvm-project/clang/test/Sema/uninit-variables.c
// tags: sema
// review: ok
// c-note: upstream is -verify for -Wuninitialized/-Wconditional-uninitialized
// (44 expected warnings) plus no-warning shapes. SafeC requires initialised
// locals, so every `int x;` becomes `var x: i32 = 0;` and the warning cases
// keep their control flow so the same uses happen; blocks, goto, VLA sizeof,
// setjmp and the require-explicit-initialization attribute have no SafeC form
// and are folded to plain code. Pointer parameters become i32 descriptors.
// main is added for the run-mode area.
type size_t = usize;

fn malloc(size: usize) -> i32 {
    return 0;
}

fn test1() -> i32 {
    var x: i32 = 0;
    return x;
}

fn test2() -> i32 {
    var x: i32 = 0;
    return x;
}

fn test3() -> i32 {
    var x: i32 = 0;
    x = 0;
    return x;
}

fn test4() -> i32 {
    var x: i32 = 0;
    x += 1;
    return x;
}

fn test5() -> i32 {
    var x: i32 = 0;
    var y: i32 = 0;
    x = y;
    return x;
}

fn test6() -> i32 {
    var x: i32 = 0;
    x += 2;
    return x;
}

fn test7(y: i32) -> i32 {
    var x: i32 = 0;
    if (y != 0) {
        x = 1;
    }
    return x;
}

fn test7b(y: i32) -> i32 {
    var x: i32 = 0;
    if (y != 0) {
        x = 1;
    }
    return x;
}

fn test8(y: i32) -> i32 {
    var x: i32 = 0;
    if (y != 0) {
        x = 1;
    } else {
        x = 0;
    }
    return x;
}

fn test9(n: i32) -> i32 {
    var x: i32 = 0;
    var i: i32 = 0;
    for (i = 0; i < n; i += 1) {
        if (i == n - 1) {
            break;
        }
        x = 1;
    }
    return x;
}

fn test10(n: c_uint) -> i32 {
    var x: i32 = 0;
    var i: c_uint = 0;
    for (i = 0; i < n; i += 1) {
        x = 1;
    }
    return x;
}

fn test11(n: c_uint) -> i32 {
    var x: i32 = 0;
    var i: c_uint = 0;
    for (i = 0; i <= n; i += 1) {
        x = 1;
    }
    return x;
}

fn test12(n: c_uint) -> i32 {
    var i: c_uint = 0;
    for (i = 0; i < n; i += 1) {
        if (i == n) {
            break;
        }
    }
    return i as i32;
}

fn test13() -> i32 {
    var i: i32 = 0;
    return i;
}

fn test15b() -> i32 {
    var x: i32 = 0;
    return x;
}

type MyInt = i32;

fn test26() -> i32 {
    var x: MyInt = 0;
    return x;
}

fn test27() -> i32 {
    return 4;
}

fn test28() -> i32 {
    var len: i32 = 0;
    return len;
}

fn test_34() -> i32 {
    var x: i32 = 0;
    var sink: i32 = x;
    return x;
}

fn test18(x: i32, y: i32) -> i32 {
    var z: i32 = 0;
    if (x != 0) {
        if (y != 0) {
            z = 1;
            return z;
        }
    }
    return 0;
}

fn test24(flag: i32) -> c_uint {
    var val: c_uint = 0;
    if (flag != 0) {
        val = 1;
    }
    if (flag == 0) {
        val = 1;
    }
    return val;
}

fn test25() -> f32 {
    var x: f32 = 0.0;
    return x;
}

fn test39(x: i32) -> i32 {
    var y: i32 = 0;
    var z: i32 = x + y;
    return z;
}

fn test40(x: i32) -> i32 {
    var y: i32 = 0;
    if (x != 0) {
        return 1;
    }
    return y;
}

fn test41(x: i32) -> i32 {
    var y: i32 = 0;
    if (x != 0) {
        y = 1;
    }
    return y;
}

fn test42() -> i32 {
    var a: i32 = 0;
    a = 30;
    return a;
}

fn test43_aux(x: i32) -> i32 {
    return x;
}

fn test44(i0: i32) -> i32 {
    var x: i32 = i0;
    var y: i32 = 0;
    var i: i32 = 0;
    for (i = 0; i < 10; i += 1) {
        var t: i32 = test43_aux(x);
        x += 1;
        x += y;
    }
    return x;
}

fn test45(j: i32) -> i32 {
    var x: i32 = 1;
    var y: i32 = x + 1;
    if (y != 0) {
        return x;
    }
    return y;
}

fn test46() -> i32 {
    var c: i32 = 0;
    var i: i32 = 0;
    if (i != 0) {
        c = i;
    } else {
        c = 1;
    }
    return c;
}

fn test51() -> i32 {
    var a: i32 = 0;
    a = 42;
    return a;
}

fn test52(a: i32, b: i32) -> i32 {
    var x: i32 = 0;
    var cond: i32 = 0;
    if (a != 0) {
        cond = 1;
    }
    if (b != 0) {
        cond = 1;
    }
    if (cond == 0) {
        x = 1;
    } else {
        x = 2;
    }
    return x;
}

fn test53() -> i32 {
    var x: i32 = 0;
    var y: i32 = x;
    return y;
}

fn compound_assign(arr0: i32, n: i32) -> i32 {
    var sum: i32 = 0;
    var i: i32 = 0;
    for (i = 0; i < n; i += 1) {
        sum += arr0;
    }
    if (n == 0) {
        return 0;
    }
    return sum / n;
}

fn compound_assign_2() -> i32 {
    var x: i32 = 0;
    x += 1;
    return x;
}

fn compound_assign_3() -> i32 {
    var x: i32 = 0;
    x *= 0;
    return x;
}

fn self_init_in_cond(p: i32) -> i32 {
    var n: i32 = -1;
    if (p != 0) {
        n = p;
    }
    return n;
}

struct empty {
    dummy: i32,
}

struct full_of_empty {
    e: empty,
}

fn empty_test_1() -> empty {
    var e: empty = empty { dummy: 0 };
    return e;
}

fn empty_test_2() -> full_of_empty {
    var e: full_of_empty = full_of_empty { e: empty { dummy: 0 } };
    return e;
}

struct with_explicit_field {
    x: i32,
    y: i32,
}

struct with_explicit_array {
    arr0: i32,
    arr1: i32,
}

fn aggregate() -> i32 {
    var a: with_explicit_field = with_explicit_field { x: 0, y: 0 };
    var b: with_explicit_field = with_explicit_field { x: 1, y: 0 };
    var c: with_explicit_field = with_explicit_field { x: 1, y: 2 };
    var d: with_explicit_field = with_explicit_field { x: 0, y: 3 };
    var e: with_explicit_array = with_explicit_array { arr0: 1, arr1: 0 };
    return a.x + b.x + c.x + d.y + e.arr0;
}

fn main() -> i32 {
    var r: i32 = 0;
    r += test1();
    r += test2();
    r += test3();
    r += test4();
    r += test5();
    r += test6();
    r += test7(1);
    r += test7b(0);
    r += test8(1);
    r += test9(3);
    r += test10(3);
    r += test11(2);
    r += test12(3);
    r += test13();
    r += test15b();
    r += test26();
    r += test27();
    r += test28();
    r += test_34();
    r += test18(1, 1);
    r += test24(1) as i32;
    r += test25() as i32;
    r += test39(1);
    r += test40(0);
    r += test41(1);
    r += test42();
    r += test44(0);
    r += test45(0);
    r += test46();
    r += test51();
    r += test52(0, 0);
    r += test53();
    r += compound_assign(1, 2);
    r += compound_assign_2();
    r += compound_assign_3();
    r += self_init_in_cond(1);
    var et1: empty = empty_test_1();
    var et2: full_of_empty = empty_test_2();
    r += aggregate();
    return r & 0;
}
