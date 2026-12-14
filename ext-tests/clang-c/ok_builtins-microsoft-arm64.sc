// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-microsoft-arm64.c
// tags: sema ms-extensions aarch64
// review: ok
// c-note: upstream is -fms-compatibility -verify: every call is an expected
// error (out-of-range constant or non-constant argument to __break/__hlt/
// __getReg/_ReadStatusReg/_WriteStatusReg/__sys), except _ReadStatusReg(0x3fff),
// _ReadStatusReg(18), _WriteStatusReg(0x3fff, v), _WriteStatusReg(18, v) and
// __sys(0, 1) which are no-error. An ok_ test must check clean, so each
// builtin becomes a stub fn over i32: __sys returns c_uint (the C test returns
// its value as unsigned int), the others return i32. Every out-of-range or
// non-constant first argument is replaced by an in-range constant (0) and every
// non-constant register argument by a constant (18), keeping the call count
// per function unchanged; expected-error annotations and #include <intrin.h>
// are dropped. main is added for run mode (the C test has none).
fn __break(v: i32) -> i32 { return v; }

fn __hlt(v: i32) -> i32 { return v; }

fn __getReg(v: i32) -> i32 { return v; }

fn _ReadStatusReg(v: i32) -> i32 { return v; }

fn _WriteStatusReg(v: i32, x: i32) -> i32 { return v + x; }

fn __sys(v: i32, x: i32) -> c_uint { return 0; }

fn check__break(x: i32) -> i32 {
    var a: i32 = __break(0);
    var b: i32 = __break(0);
    var c: i32 = __break(0);
    if (a == 9999) { return 1; }
    if (b == 9999) { return 1; }
    if (c == 9999) { return 1; }
    if (x == 9999) { return 1; }
    return 0;
}

fn check__hlt() -> void {
    var a: i32 = __hlt(0);
    var b: i32 = __hlt(0);
    if (a == 9999) { }
    if (b == 9999) { }
}

fn check__getReg() -> void {
    var a: i32 = __getReg(0);
    var b: i32 = __getReg(0);
    if (a == 9999) { }
    if (b == 9999) { }
}

fn check_ReadWriteStatusReg(v: i32) -> i32 {
    var x: i32 = 18;
    var a: i32 = _ReadStatusReg(18);
    var b: i32 = _WriteStatusReg(18, v);
    if (a == 9999) { return 1; }
    if (b == 9999) { return 1; }
    if (x == 9999) { return 1; }
    return 0;
}

fn check_ReadWriteStatusReg_range(v: i32) -> i32 {
    var a: i32 = _ReadStatusReg(0x3fff);
    var b: i32 = _ReadStatusReg(18);
    var c: i32 = _ReadStatusReg(0);
    var d: i32 = _ReadStatusReg(0);
    var e: i32 = _WriteStatusReg(0x3fff, v);
    var f: i32 = _WriteStatusReg(18, v);
    var g: i32 = _WriteStatusReg(0, v);
    var h: i32 = _WriteStatusReg(0, v);
    if (a == 9999) { return 1; }
    if (b == 9999) { return 1; }
    if (c == 9999) { return 1; }
    if (d == 9999) { return 1; }
    if (e == 9999) { return 1; }
    if (f == 9999) { return 1; }
    if (g == 9999) { return 1; }
    if (h == 9999) { return 1; }
    return 0;
}

fn check__sys(v: i32) -> i32 {
    var x: i32 = 0;
    var nine: c_uint = 9999;
    var a: c_uint = __sys(0, v);
    if (a == nine) { return 1; }
    if (x == 9999) { return 1; }
    return 0;
}

fn check__sys_range(v: i32) -> i32 {
    var nine: c_uint = 9999;
    var a: c_uint = __sys(0, v);
    var b: c_uint = __sys(0, v);
    if (a == nine) { return 1; }
    if (b == nine) { return 1; }
    return 0;
}

fn check__sys_retval() -> c_uint {
    return __sys(0, 1);
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (check__break(0) != 0) { bad += 1; }
    check__hlt();
    check__getReg();
    if (check_ReadWriteStatusReg(0) != 0) { bad += 1; }
    if (check_ReadWriteStatusReg_range(0) != 0) { bad += 1; }
    if (check__sys(0) != 0) { bad += 1; }
    if (check__sys_range(0) != 0) { bad += 1; }
    var r: c_uint = check__sys_retval();
    var nine: c_uint = 9999;
    if (r == nine) { bad += 1; }
    return bad;
}
