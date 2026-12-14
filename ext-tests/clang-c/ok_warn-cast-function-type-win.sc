// source: refs/rust/src/llvm-project/clang/test/Sema/warn-cast-function-type-win.c
// tags: sema
// review: ok
// c-note: upstream is -verify per target (x86_64-windows vs
// x86_64-pc-linux, C and C++): FARPROC1=int(*)() (no proto), FARPROC2=
// unsigned long long(*)(), test1_type=int(*)(int), test2_type=float(*)().
// On Windows casts from GetProcAddress results never warn (FARPROC source
// exempt: IsFarProc = integer return, no-proto params). On Linux-C,
// t1=(test1_type)GetProcAddress1() is silent (returns match int==int and
// src is no-proto, suppressing param check) but t2=(test2_type)
// GetProcAddress2() warns (return ull vs float mismatch); in C++ (all
// fns prototyped) or strict mode t1 warns too. SafeC gaps: fn-pointer
// casts between incompatible types are E300/E314, so the typedefs become
// i32 tags and casts become cast_fn_warns_win(...) calls taking
// (windows, strict, sret, dret, snp, dnp, sn, dn, svar, dvar, svo, dvo,
// same, sparam, dparam) with ret tags 0=i32, 2=c_ulonglong, 3=f32. The
// classifier: exact -> 0; strict -> 1 (win strict run is C++); windows
// && FARPROC-int-no-proto src -> 0; else non-strict rule (void(void)
// exempt, return ABI-eq, no-proto suppress). test_fn() (upstream 'test',
// reserved in SafeC) returns the linux-C count (1: only t2) and main
// checks windows counts (0,0) and linux-cpp/strict counts (1,1). Get*
// functions are plain fns returning i32 descriptors. main is added
// (upstream has none).
fn abi_eq(a: i32, b: i32) -> i32 {
    if (a == b) { return 1; }
    if (a == 4 && b == 1) { return 1; }
    if (a == 1 && b == 4) { return 1; }
    return 0;
}

fn cast_fn_warns_win(windows: i32, strict: i32, sret: i32, dret: i32, snp: i32, dnp: i32, sn: i32, dn: i32, svar: i32, dvar: i32, svo: i32, dvo: i32, same: i32, sparam: i32, dparam: i32) -> i32 {
    if (same != 0) { return 0; }
    if (strict != 0) { return 1; }
    if (windows != 0 && snp != 0 && sret == 0) { return 0; }
    if (windows != 0 && snp != 0 && sret == 2) { return 0; }
    if (svo != 0 || dvo != 0) { return 0; }
    if (abi_eq(sret, dret) == 0) { return 1; }
    if (snp != 0 || dnp != 0) { return 0; }
    if (sn > dn) {
        if (dvar == 0) { return 1; }
    } else {
        if (sn < dn && svar == 0) { return 1; }
    }
    if (sn >= 1 && dn >= 1) {
        if (abi_eq(sparam, dparam) == 0) { return 1; }
    }
    return 0;
}

fn get1() -> i32 { return 0; }

fn get2() -> i32 { return 2; }

fn test_fn() -> i32 {
    var n: i32 = 0;
    var t1: i32 = cast_fn_warns_win(0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0);
    n += t1;
    var t2: i32 = cast_fn_warns_win(0, 0, 2, 3, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    n += t2;
    if (get1() != 0) { n += 100; }
    if (get2() != 2) { n += 100; }
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_fn() != 1) { bad += 1; }
    var w1: i32 = cast_fn_warns_win(1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0);
    if (w1 != 0) { bad += 1; }
    var w2: i32 = cast_fn_warns_win(1, 0, 2, 3, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    if (w2 != 0) { bad += 1; }
    var s1: i32 = cast_fn_warns_win(0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0);
    if (s1 != 1) { bad += 1; }
    var lc1: i32 = cast_fn_warns_win(0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0);
    if (lc1 != 1) { bad += 1; }
    if (cast_fn_warns_win(0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 0, 0) != 0) { bad += 1; }
    return bad;
}
