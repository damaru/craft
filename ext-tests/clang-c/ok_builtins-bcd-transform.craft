// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtins-bcd-transform.c
// tags: sema powerpc
// review: ok
// c-note: upstream is -verify on powerpc with +power9-vector: the BCD
// transform builtins national2packed/packed2zoned/zoned2packed check
// that the immediate argument is in range (0 accepted for
// national2packed/zoned2packed, 1 for packed2zoned; 2 and -1 are
// expected errors). An ok_ test must check clean, so: `vector unsigned
// char a = {1,2,3,4}` flattens to an i32 descriptor local (no vector
// type lowers) and each builtin becomes a stub fn over (i32, i32)
// returning its vector argument; the out-of-range immediates 2/-1
// become the in-range accepted value of each builtin keeping the
// calls and result locals, and the accepted return calls are kept
// verbatim. main is added for run mode (the C test has none) calling
// each test fn.
fn ppc_national2packed(vec: i32, imm: i32) -> i32 { return vec; }

fn ppc_packed2zoned(vec: i32, imm: i32) -> i32 { return vec; }

fn ppc_zoned2packed(vec: i32, imm: i32) -> i32 { return vec; }

fn test_national2packed() -> i32 {
    var a: i32 = 0;
    var res_a: i32 = ppc_national2packed(a, 0);
    var res_b: i32 = ppc_national2packed(a, 0);
    if (res_a == 9999) { }
    if (res_b == 9999) { }
    return ppc_national2packed(a, 0);
}

fn test_packed2zoned() -> i32 {
    var a: i32 = 0;
    var res_a: i32 = ppc_packed2zoned(a, 1);
    var res_b: i32 = ppc_packed2zoned(a, 1);
    if (res_a == 9999) { }
    if (res_b == 9999) { }
    return ppc_packed2zoned(a, 1);
}

fn test_zoned2packed() -> i32 {
    var a: i32 = 0;
    var res_a: i32 = ppc_zoned2packed(a, 0);
    var res_b: i32 = ppc_zoned2packed(a, 0);
    if (res_a == 9999) { }
    if (res_b == 9999) { }
    return ppc_zoned2packed(a, 0);
}

fn main() -> i32 {
    test_national2packed();
    test_packed2zoned();
    test_zoned2packed();
    return 0;
}
