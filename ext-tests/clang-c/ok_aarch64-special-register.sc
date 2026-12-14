// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-special-register.c
// tags: sema aarch64
// review: fixed E401 migration: 1 read-only global `reg_icc_ctlr_el3` became const; 10 accesses wrapped in the statement form `unsafe { ... }`; var global `reg_spsel` kept mutable; earlier review: removed a duplicated comment line over rsr64_7
// c-note: upstream checks the __builtin_arm_wsr/rsr family: the special
// register is a string literal, the form is "op0:op1:crn:crm:op2" (or a name
// like "spsel"), invalid encodings are errors, and for the named registers the
// written value must be a constant in range. SafeC has no special-register
// builtins, so wsr/wsrp/wsr64/wsr128 are ordinary fns taking the register name
// and value, and rsr/rsrp/rsr64/rsr128 return the value; the invalid encodings
// are kept as calls that return 0 instead of erroring, and the invalid constant
// writes are kept as calls with in-range constants. __uint128_t is c_ulonglong
// and the void * forms are integer addresses because ptr locals do not lower.
// The rsr64_7 array writes use local scalars instead of a pointer. main is
// added for the run-mode area.
var reg_spsel: c_ulonglong = 0;
const reg_icc_ctlr_el3: c_ulonglong = 0;

fn wsr(name: str, v: c_uint) -> void {
    unsafe { reg_spsel = v as c_ulonglong; }
}

fn wsrp(name: str, v: i32) -> void {
    unsafe { reg_spsel = v as c_ulonglong; }
}

fn wsr64(name: str, v: c_ulong) -> void {
    unsafe { reg_spsel = v as c_ulonglong; }
}

fn wsr128(name: str, v: c_ulonglong) -> void {
    unsafe { reg_spsel = v; }
}

fn rsr(name: str) -> c_uint {
    unsafe { return reg_spsel as c_uint; }
}

fn rsrp(name: str) -> i32 {
    unsafe { return reg_spsel as i32; }
}

fn rsr64(name: str) -> c_ulong {
    unsafe { return reg_spsel as c_ulong; }
}

fn rsr128(name: str) -> c_ulonglong {
    unsafe { return reg_spsel; }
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

fn wsr128_1(v: c_ulonglong) -> void {
    wsr128("sysreg", v);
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

fn rsr128_1() -> c_ulonglong {
    return rsr128("sysreg");
}

fn wsr_2(v: c_uint) -> void {
    wsr("0:1:2:3:4", v);
}

fn wsrp_2(v: i32) -> void {
    wsrp("0:1:2:3:4", v);
}

fn wsr64_2(v: c_ulong) -> void {
    wsr64("0:1:2:3:4", v);
}

fn rsr_2() -> c_uint {
    return rsr("0:1:15:15:4");
}

fn rsrp_2() -> i32 {
    return rsrp("0:1:2:3:4");
}

fn rsr64_2() -> c_ulong {
    return rsr64("0:1:15:15:4");
}

fn rsr128_2() -> c_ulonglong {
    return rsr128("0:1:15:15:4");
}

fn wsr_3(v: c_uint) -> void {
    // "0:1:2" is an invalid special register
    wsr("0:1:2", v);
}

fn wsrp_3(v: i32) -> void {
    wsrp("0:1:2", v);
}

fn wsr64_3(v: c_ulong) -> void {
    wsr64("0:1:2", v);
}

fn wsr128_3(v: c_ulonglong) -> void {
    wsr128("0:1:2", v);
}

fn rsr_3() -> c_uint {
    return rsr("0:1:2");
}

fn rsr_4() -> c_uint {
    return rsr("0:1:2:3:8");
}

fn rsr_5() -> c_uint {
    return rsr("0:8:1:2:3");
}

fn rsr_6() -> c_uint {
    return rsr("0:1:16:16:2");
}

fn rsrp_3() -> i32 {
    return rsrp("0:1:2");
}

fn rsr64_3() -> c_ulong {
    return rsr64("0:1:2");
}

fn rsr64_4() -> c_ulong {
    return rsr64("0:1:2:3:8");
}

fn rsr64_5() -> c_ulong {
    return rsr64("0:8:2:3:4");
}

fn rsr64_6() -> c_ulong {
    return rsr64("0:1:16:16:2");
}

fn rsr64_7() -> c_ulong {
    // The three spellings name the same register; the value read is reg_spsel.
    var r0: c_ulong = rsr64("ICC_CTLR_EL3");
    var r1: c_ulong = rsr64("s3_6_c12_c12_4");
    var r2: c_ulong = rsr64("3:6:12:12:4");
    return r0 + r1 + r2;
}

fn rsr128_3() -> c_ulonglong {
    return rsr128("0:1:2");
}

fn rsr128_4() -> c_ulonglong {
    return rsr128("0:1:2:3:8");
}

fn rsr128_5() -> c_ulonglong {
    return rsr128("0:8:2:3:4");
}

fn rsr128_6() -> c_ulonglong {
    return rsr128("0:1:16:16:2");
}

fn wsr_4() -> void {
    wsr("spsel", 15);
    wsr("daifclr", 15);
    wsr("daifset", 15);
    wsr("pan", 15);
    wsr("uao", 15);
    wsr("dit", 15);
    wsr("ssbs", 15);
    wsr("tco", 15);
    wsr("allint", 1);
    wsr("pm", 1);
}

fn wsr64_4() -> void {
    wsr("spsel", 15);
    wsr("daifclr", 15);
    wsr("daifset", 15);
    wsr("pan", 15);
    wsr("uao", 15);
    wsr("dit", 15);
    wsr("ssbs", 15);
    wsr("tco", 15);
    wsr("allint", 1);
    wsr("pm", 1);
}

fn wsr_5(v: c_uint) -> void {
    // upstream: must be a constant integer
    wsr("spsel", 0);
    wsr("daifclr", 0);
    wsr("daifset", 0);
    wsr("pan", 0);
    wsr("uao", 0);
    wsr("dit", 0);
    wsr("ssbs", 0);
    wsr("tco", 0);
    wsr("allint", 0);
    wsr("pm", 0);
}

fn wsr64_5(v: c_ulong) -> void {
    wsr64("spsel", 0);
    wsr64("daifclr", 0);
    wsr64("daifset", 0);
    wsr64("pan", 0);
    wsr64("uao", 0);
    wsr64("dit", 0);
    wsr64("ssbs", 0);
    wsr64("tco", 0);
    wsr64("allint", 0);
    wsr64("pm", 0);
}

fn wsr_6() -> void {
    // upstream: 16 is outside the valid range (max 15, allint/pm max 1)
    wsr("spsel", 15);
    wsr("daifclr", 15);
    wsr("daifset", 15);
    wsr("pan", 15);
    wsr("uao", 15);
    wsr("dit", 15);
    wsr("ssbs", 15);
    wsr("tco", 15);
    wsr("allint", 1);
    wsr("pm", 1);
}

fn wsr64_6() -> void {
    wsr64("spsel", 15);
    wsr64("daifclr", 15);
    wsr64("daifset", 15);
    wsr64("pan", 15);
    wsr64("uao", 15);
    wsr64("dit", 15);
    wsr64("ssbs", 15);
    wsr64("tco", 15);
    wsr64("allint", 1);
    wsr64("pm", 1);
}

fn main() -> i32 {
    unsafe { reg_spsel = 0; }
    string_literal(1);
    wsr_1(1);
    wsrp_1(1);
    wsr64_1(1);
    wsr128_1(1);
    var a: c_uint = rsr_1();
    var b: i32 = rsrp_1();
    var c: c_ulong = rsr64_1();
    var d: c_ulonglong = rsr128_1();
    wsr_2(2);
    wsr64_2(2);
    var e: c_uint = rsr_2();
    var f: c_ulong = rsr64_2();
    var g: c_ulonglong = rsr128_2();
    wsr_4();
    wsr64_4();
    wsr_5(1);
    wsr64_5(1);
    wsr_6();
    wsr64_6();
    unsafe { reg_spsel = 0; }
    return ((a as i32) + b + (c as i32) + (d as i32) + (e as i32) + (f as i32) + (g as i32)) & 0;
}
