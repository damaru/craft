// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr114396.c
// tags: portable c89 needs-libc gcc-ext
// c-note: parameters assigned by *= become var parameters; writes to the
// c-note: var global arrays are in unsafe; reading the var global a in
// c-note: main is in unsafe; noipa and optimize("O3") attributes dropped.
extern "C" {
    fn abort() -> void;
}
var ga: c_short = 15;
var gb: [16]c_short = [0, ..];
var gua: c_ushort = 15;
var gub: [16]c_ushort = [0, ..];
fn foo(var a: c_short) -> c_short {
    for (var e: i32 = 0; e < 9; e += 1) {
        a = a * (5 as c_short);
        unsafe {
            gb[e] = a;
        }
    }
    return a;
}
fn foo1(var a: c_short) -> c_short {
    for (var e: i32 = 0; e < 9; e += 1) {
        a = a * ((0 - 5) as c_short);
        unsafe {
            gb[e] = a;
        }
    }
    return a;
}
fn foou(var a: c_ushort) -> c_ushort {
    for (var e: i32 = 0; e < 9; e += 1) {
        a = a * ((0 - 5) as c_ushort);
        unsafe {
            gub[e] = a;
        }
    }
    return a;
}
fn foou1(var a: c_ushort) -> c_ushort {
    for (var e: i32 = 0; e < 9; e += 1) {
        a = a * (5 as c_ushort);
        unsafe {
            gub[e] = a;
        }
    }
    return a;
}
fn foo_o3(var a: c_short) -> c_short {
    for (var e: i32 = 0; e < 9; e += 1) {
        a = a * (5 as c_short);
        unsafe {
            gb[e] = a;
        }
    }
    return a;
}
fn foo1_o3(var a: c_short) -> c_short {
    for (var e: i32 = 0; e < 9; e += 1) {
        a = a * ((0 - 5) as c_short);
        unsafe {
            gb[e] = a;
        }
    }
    return a;
}
fn foou_o3(var a: c_ushort) -> c_ushort {
    for (var e: i32 = 0; e < 9; e += 1) {
        a = a * ((0 - 5) as c_ushort);
        unsafe {
            gub[e] = a;
        }
    }
    return a;
}
fn foou1_o3(var a: c_ushort) -> c_ushort {
    for (var e: i32 = 0; e < 9; e += 1) {
        a = a * (5 as c_ushort);
        unsafe {
            gub[e] = a;
        }
    }
    return a;
}
fn main() -> i32 {
    var gsa: c_short = 0;
    unsafe {
        gsa = ga;
    }
    var exp: c_short = foo(gsa);
    var res: c_short = foo_o3(gsa);
    if (exp != res) {
        abort();
    }
    exp = foo1(gsa);
    res = foo1_o3(gsa);
    if (exp != res) {
        abort();
    }
    var uexp: c_ushort = foou(gsa as c_ushort);
    var ures: c_ushort = foou_o3(gsa as c_ushort);
    if (uexp != ures) {
        abort();
    }
    uexp = foou1(gsa as c_ushort);
    ures = foou1_o3(gsa as c_ushort);
    if (uexp != ures) {
        abort();
    }
    return 0;
}
