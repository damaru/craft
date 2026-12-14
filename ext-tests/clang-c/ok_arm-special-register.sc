// source: refs/rust/src/llvm-project/clang/test/Sema/arm-special-register.c
// tags: sema
// review: fixed E401 migration: 8 accesses wrapped in the statement form `unsafe { ... }`; var global `reg_sysreg` kept mutable; earlier review: string_literal keeps upstream's non-string first argument (name "0") instead of a valid register
// c-note: upstream checks the __builtin_arm_wsr/wsrp/wsr64 and rsr/rsrp/rsr64
// family on the 32-bit arm triple: the register name must be a string literal
// in cp-prefixed form, the wsr forms take 5 fields while wsr64/rsr64 take 3,
// and out-of-range op/cr fields are invalid. SafeC has no special-register
// builtins, so wsr/wsrp/wsr64/rsr/rsrp/rsr64 are ordinary fns taking the
// register name and value (following ok_aarch64-special-register.sc: a shared
// reg_sysreg cell, writes store, reads return it), and every wrapper keeps
// its exact upstream name, register string and value type. The invalid
// encodings and the non-literal first argument are kept as calls that simply
// store/return 0 instead of erroring (the non-literal `0` is written as the
// register name "0", as in ok_aarch64-special-register.sc), so the file
// checks clean (ok_
// contract). unsigned is c_uint, unsigned long is c_ulong (the aarch64 twin
// file blesses c_ulong for wsr64), and the void * forms are i32 addresses
// because ptr locals do not lower. The C test has no main, so one is added;
// it exercises every wrapper and returns the accumulated sum masked to 0.
var reg_sysreg: c_ulong = 0;

fn wsr(name: str, v: c_uint) -> void {
    unsafe { reg_sysreg = v as c_ulong; }
}

fn wsrp(name: str, v: i32) -> void {
    unsafe { reg_sysreg = v as c_ulong; }
}

fn wsr64(name: str, v: c_ulong) -> void {
    unsafe { reg_sysreg = v; }
}

fn rsr(name: str) -> c_uint {
    unsafe { return reg_sysreg as c_uint; }
}

fn rsrp(name: str) -> i32 {
    unsafe { return reg_sysreg as i32; }
}

fn rsr64(name: str) -> c_ulong {
    unsafe { return reg_sysreg; }
}

fn string_literal(v: c_uint) -> void {
    wsr("0", v);
}

fn wsr_1(v: c_uint) -> void {
    wsr("sysreg", v);
}

fn wsrp_1(v: i32) -> void {
    wsrp("sysreg", v);
}

fn wsr64_1(v: c_ulong) -> void {
    wsr64("sysreg", v);
}

fn rsr_1() -> c_uint {
    return rsr("sysreg");
}

fn rsrp_1() -> i32 {
    return rsrp("sysreg");
}

fn rsr64_1() -> c_ulong {
    return rsr64("sysreg");
}

fn wsr_2(v: c_uint) -> void {
    wsr("cp0:1:c2:c3:4", v);
}

fn wsrp_2(v: i32) -> void {
    wsrp("cp0:1:c2:c3:4", v);
}

fn wsr64_2(v: c_ulong) -> void {
    wsr64("cp0:1:c2:c3:4", v);
}

fn rsr_2() -> c_uint {
    return rsr("cp0:1:c15:c15:4");
}

fn rsrp_2() -> i32 {
    return rsrp("cp0:1:c2:c3:4");
}

fn rsr64_2() -> c_ulong {
    return rsr64("cp0:1:c2:c3:4");
}

fn wsr_3(v: c_uint) -> void {
    wsr("cp0:1:c2", v);
}

fn wsrp_3(v: i32) -> void {
    wsrp("cp0:1:c2", v);
}

fn wsr64_3(v: c_ulong) -> void {
    wsr64("cp0:1:c2", v);
}

fn rsr_3() -> c_uint {
    return rsr("cp0:1:c2");
}

fn rsrp_3() -> i32 {
    return rsrp("cp0:1:c2");
}

fn rsr64_3() -> c_ulong {
    return rsr64("cp0:1:c15");
}

fn rsr_4() -> c_uint {
    return rsr("0:1:2:3:4");
}

fn rsr_5() -> c_uint {
    return rsr("cp0:1:c2:c3:8");
}

fn rsr_6() -> c_uint {
    return rsr("cp0:8:c1:c2:3");
}

fn rsr_7() -> c_uint {
    return rsr("cp0:1:c16:c16:2");
}

fn rsrp_4() -> i32 {
    return rsrp("0:1:2:3:4");
}

fn rsr64_4() -> c_ulong {
    return rsr64("0:1:2");
}

fn rsr64_5() -> c_ulong {
    return rsr64("cp0:8:c1");
}

fn rsr64_6() -> c_ulong {
    return rsr64("cp0:1:c16");
}

fn main() -> i32 {
    unsafe { reg_sysreg = 0; }
    string_literal(1);
    wsr_1(1);
    wsrp_1(1);
    wsr64_1(1);
    var a: c_uint = rsr_1();
    var b: i32 = rsrp_1();
    var c: c_ulong = rsr64_1();
    wsr_2(2);
    wsrp_2(2);
    wsr64_2(2);
    var d: c_uint = rsr_2();
    var e: i32 = rsrp_2();
    var f: c_ulong = rsr64_2();
    wsr_3(3);
    wsrp_3(3);
    wsr64_3(3);
    var g: c_uint = rsr_3();
    var h: i32 = rsrp_3();
    var i: c_ulong = rsr64_3();
    var j: c_uint = rsr_4();
    var k: c_uint = rsr_5();
    var l: c_uint = rsr_6();
    var m: c_uint = rsr_7();
    var n: i32 = rsrp_4();
    var o: c_ulong = rsr64_4();
    var p: c_ulong = rsr64_5();
    var q: c_ulong = rsr64_6();
    unsafe { reg_sysreg = 0; }
    return ((a as i32) + b + (c as i32) + (d as i32) + e + (f as i32)
            + (g as i32) + h + (i as i32) + (j as i32) + (k as i32)
            + (l as i32) + (m as i32) + n + (o as i32) + (p as i32)
            + (q as i32)) & 0;
}
