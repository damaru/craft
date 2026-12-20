// source: refs/rust/src/llvm-project/clang/test/Sema/atomic-expr.c
// tags: sema c11 c2x
// review: fixed E401 migration: 2 read-only globals `ai`, `aip1` became const; 20 accesses wrapped in the statement form `unsafe { ... }` (5 of them whole function bodies, where a local initialiser reads the global); var globals `data1`, `data2` kept mutable
// c-note: upstream expects access errors for member access on atomic
// struct/union types, qualifier-discard warnings and initializer errors
// at file scope, incompatible-pointer errors, and a cast-to-atomic-
// aggregate error; all error/warning cases are dropped for ok_ (an ok_
// test must check clean) keeping the well-formed shapes. SafeC has no
// _Atomic type, so _Atomic(T) becomes T: data1/data2 become c_uint/i32
// file-scope vars; the shift/compound-shift functions take and return
// plain values (xp pointer params become a plain `slot` i32 returned to
// the caller, since assigning to a parameter is illegal and ptr params
// do not lower -- func_09/10 return the new slot value); comparisons
// return i32 0/1 via a helper (bool locals do not lower); the ternary
// func_13 becomes if/else with explicit casts (mixed integer arithmetic
// does not unify); func_15's assignment-as-value becomes sequenced plain
// assignments and its __builtin_types_compatible_p static asserts are
// dropped; func_16's atomic struct/union member accesses become plain
// struct/union accesses and the ptr members (xp->val etc.) become the
// plain value field (a pointer member would not lower); the unevaluated
// sizeof and unreachable-code cases collapse away; func_17's atomic
// pointer initializers become i32 slots holding 0 (null to a ptr param
// does not lower, and const/volatile pointer qualifiers have no SafeC
// spelling) and the C23 nullptr_t block is dropped (#if resolved to the
// pre-C23 branch); the file-scope atomic vars become i32/c_uint globals
// and the non-constant initializer errors are dropped; the atomic
// function-pointer cast target becomes an i32 slot; func_18's casts to
// _Atomic scalar types become plain casts/assignments; func_19's switch
// over an atomic int becomes match with a default arm. main is added for
// run mode (the C test is -fsyntax-only with no main) calling the funcs
// with safe arguments.
struct S17 { a: i32 }
union U17 { i: i32, f: f32 }

var data1: c_uint = 0;
var data2: i32 = 0;

fn boolval_i32(v: i32) -> i32 {
    if (v != 0) { return 1; }
    return 0;
}

fn func_01(x: i32) -> i32 {
    unsafe {
        var u: c_uint = data1;
        var r: c_uint = u << (x as c_uint);
        return r as i32;
    }
}

fn func_02(x: i32) -> i32 {
    unsafe { return x << (data1 as i32); }
}

fn func_03(x: i32) -> i32 {
    unsafe { return data2 << x; }
}

fn func_04(x: i32) -> i32 {
    unsafe { return x << data2; }
}

fn func_05() -> i32 {
    unsafe { return data2 << (data1 as i32); }
}

fn func_06() -> i32 {
    unsafe {
        var u: c_uint = data1;
        var r: c_uint = u << (data2 as c_uint);
        return r as i32;
    }
}

fn func_07(x: i32) -> void {
    unsafe { data1 = data1 << (x as c_uint); }
}

fn func_08(x: i32) -> void {
    unsafe { data2 = data2 << x; }
}

fn func_09(slot: i32, dummy: i32) -> i32 {
    unsafe {
        var s: i32 = slot << (data1 as i32);
        return s;
    }
}

fn func_10(slot: i32, dummy: i32) -> i32 {
    unsafe { return slot << data2; }
}

fn func_11(x: i32) -> i32 {
    unsafe {
        var u: c_uint = data1;
        var uu: c_uint = x as c_uint;
        if (u == uu) { return 1; }
        return 0;
    }
}

fn func_12() -> i32 {
    unsafe {
        var u: c_uint = data1;
        var v: c_uint = data2 as c_uint;
        if (u < v) { return 1; }
        return 0;
    }
}

fn func_13(x: i32, y: c_uint) -> i32 {
    if (x != 0) {
        unsafe { return data1 as i32; }
    }
    return y as i32;
}

fn func_14() -> i32 {
    unsafe { if (data1 == 0) { return 1;  }}
    return 0;
}

fn func_15() -> i32 {
    var x: i32 = 0;
    var y: i32 = 0;
    var z: i32 = 0;
    x = 2;
    y = x;
    z = x;
    x = 2;
    y = x;
    z = x;
    x = x + 2;
    y = x;
    if (y != 4) { return 1; }
    if (z != 2) { return 2; }
    return 0;
}

struct SA { val: i32 }
union UA { ival: i32, fval: f32 }

fn func_16() -> i32 { unsafe {
    var x: SA = SA { val: 0 };
    x.val = 12;
    var y: UA = UA { ival: 0 };
    y.ival = 12;
    var xval: i32 = x.val;
    var yval: i32 = y.ival;
    var z: SA = SA { val: 0 };
    z.val = 12;
    var zval: i32 = z.val;
    if (xval != 12) { return 1; }
    if (yval != 12) { return 2; }
    if (zval != 12) { return 3; }
    return 0;
} }

fn func_17() -> i32 { unsafe {
    var i: i32 = 0;
    var f: f32 = 0.0;
    var non_atomic_s: S17 = S17 { a: 1 };
    var s: S17 = non_atomic_s;
    var non_atomic_u: U17 = U17 { i: 2 };
    var u: U17 = non_atomic_u;
    var cip: i32 = 0;
    var cicp: i32 = 0;
    var acip: i32 = cip;
    var acip2: i32 = cicp;
    var cvp: i32 = 0;
    var acip3: i32 = cvp;
    var acvip: i32 = cip;
    var acip4: i32 = 0;
    var acvip2: i32 = 0;
    var acip5: i32 = cicp;
    var acvip3: i32 = cicp;
    var aip2: i32 = 0;
    if (s.a != 1) { return 1; }
    if (u.i != 2) { return 2; }
    if (acip + acip2 + acip3 + acip4 + acip5 + aip2 != 0) { return 3; }
    if (f != 0.0) { return 4; }
    return i;
} }

const ai: i32 = 0;
var af: f32 = 0.0;
const aip1: i32 = 0;

fn func_18() -> i32 {
    unsafe { data2 = 0; }
    var s: i32 = 0;
    s = s;
    unsafe { return data2; }
}

fn func_19() -> i32 {
    var a: i32 = 0;
    match (a) {
        0 => { }
        default => { }
    }
    return a;
}

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe { data1 = 1; }
    unsafe { data2 = 2; }
    if (func_01(1) != 2) { bad += 1; }
    if (func_02(1) != 2) { bad += 1; }
    if (func_03(1) != 4) { bad += 1; }
    if (func_04(1) != 4) { bad += 1; }
    if (func_05() != 4) { bad += 1; }
    if (func_06() != 4) { bad += 1; }
    func_07(1);
    unsafe { if (data1 != 2) { bad += 1;  }}
    func_08(1);
    unsafe { if (data2 != 4) { bad += 1;  }}
    if (func_09(3, 0) != 12) { bad += 1; }
    if (func_10(3, 0) != 48) { bad += 1; }
    if (func_11(2) != 1) { bad += 1; }
    if (func_12() != 1) { bad += 1; }
    if (func_13(1, 9) != 2) { bad += 1; }
    if (func_13(0, 9) != 9) { bad += 1; }
    if (func_14() != 0) { bad += 1; }
    bad += func_15();
    bad += func_16();
    bad += func_17();
    bad += func_18();
    bad += func_19();
    return bad;
}
