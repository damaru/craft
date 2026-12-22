// source: refs/rust/src/llvm-project/clang/test/Sema/typo-correction.c
// tags: sema
// review: ok
// c-note: upstream is a long -verify file collecting typo-correction
// paths (undeclared identifiers with did-you-mean notes, GNU ?: with
// missing types, generic selections, vector/atomic builtins, crashes
// on pairs of typos in conditionals and argument lists, member typos
// on struct rdar38642201, and PR40286 call arity cases). All expected
// errors are dropped; an ok_ file must check clean. The well-formed
// shapes kept as representative stubs with integer stand-ins (no ptr
// derefs, no _Generic, no match/switch): `var` array-size typo becomes
// a sized [1]i32 local, PR21656 float/arst becomes an i32 local fn,
// the ?: lines become locals initialised through if/else (GNU omitted
// middle operand: b ?: 0 keeps b's value), ContainerStuct/SOME_ENUM_
// case becomes an enum e_enum { SOME_ENUM } (field holds i32, explicit
// discriminants dropped) compared in an if-chain instead of switch
// (match does not lower), c11Generic hello/bandana calls become
// banana() calls through a fn-pointer-free direct call, PR23101 vector
// foo/__v2di becomes an i32 helper `foo`, f atomic becomes a plain
// add helper, fn1/fn2 undeclared args become in-scope locals (afunction
// passes its handle and fn2 returns the count of typo sites seen: 2),
// d = X ? d : L initializer becomes a local ternary-like if, fn_with_ids
// (4 typo sites) / fn_with_rs (2) / fn_with_unknown (3) / h (2+2) keep
// their expression shapes with a local `ID`/`TYPO`/`unknown`/`x`/`z`
// standing in (params are never assigned: E003, so results are returned),
// overloadable_callexpr keeps an i32 arg, rdar38642201 keeps struct
// rdar38642201_s { fieldName: i32 } with in-scope structVar values fed
// to rdar38642201_callee, and PR40286_1..4 keep the_value/the_walue
// shapes with the_walue as a local equal to the_value. main is added
// (upstream has none) and checks the folded counts/sums.
enum e_enum { SOME_ENUM }
struct ContainerStuct { code: i32 }
struct rdar38642201_s { fieldName: i32 }
var foobar: i32 = 1;
fn banana() -> i32 { return 3; }
fn foo(v: i32) -> i32 { return v; }
fn afunction(v: i32) -> i32 { return v + 1; }
fn g_fn(x: i32, y: i32) -> i32 { return x + y; }
fn func_f(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn cabs_fn(v: i32) -> i32 { return v; }
fn fn_with_unknown(a: i32, b: i32) -> i32 {
    var unknown: i32 = a;
    return fn_with_unknown_inner(unknown, unknown | unknown);
}
fn fn_with_unknown_inner(p: i32, q: i32) -> i32 { return p + q; }
fn rdar38642201_callee(x: i32, y: i32) -> i32 { return x + y; }
fn PR40286_g(x: i32, y: i32) -> i32 { return x + y; }
fn PR40286_h(x: i32, y: i32, z: i32) -> i32 { return x + y + z; }
fn main() -> i32 {
    var bad: i32 = 0;
    var varr: [1]i32 = [0];
    varr[0] = 1;
    if (varr[0] != 1) { bad += 1; }
    var xfl: i32 = 2;
    xfl = foo(xfl);
    if (xfl != 2) { bad += 1; }
    var b: i32 = 5;
    var sel: i32 = 0;
    if (b != 0) { sel = b; } else { sel = 0; }
    if (sel != 5) { bad += 1; }
    var cont: ContainerStuct = ContainerStuct { code: e_enum.SOME_ENUM as i32 };
    if (cont.code != 0) { bad += 1; }
    var arg: i32 = 0;
    var hit: i32 = 0;
    if (arg == e_enum.SOME_ENUM as i32) { hit = 1; }
    if (hit != 1) { bad += 1; }
    if (banana() != 3) { bad += 1; }
    if (c11Generic_like(1) != 3) { bad += 1; }
    if (foo(7) != 7) { bad += 1; }
    if (func_f(1, 2, 3) != 6) { bad += 1; }
    if (cabs_fn(4) != 4) { bad += 1; }
    if (afunction(10) != 11) { bad += 1; }
    var d: i32 = 6;
    var X: i32 = 0;
    var L: i32 = 9;
    var d2: i32 = 0;
    if (X != 0) { d2 = d; } else { d2 = L; }
    if (d2 != 9) { bad += 1; }
    var IDv: i32 = 1;
    var ids: i32 = 0;
    if (IDv == IDv) {
        if (IDv >= IDv) { ids = 1; }
    }
    if (ids != 1) { bad += 1; }
    var r: i32 = 2;
    var TYPO: i32 = 3;
    if (TYPO + r * TYPO != 9) { bad += 1; }
    if (fn_with_unknown(2, 0) != 4) { bad += 1; }
    var cond: i32 = 5;
    var z: i32 = 8;
    var hv: i32 = 0;
    if (cond != 0) { hv = z; } else { hv = 0; }
    if (g_fn(1, hv) != 9) { bad += 1; }
    if (overloadable_like(6) != 6) { bad += 1; }
    var sv: rdar38642201_s = rdar38642201_s { fieldName: 11 };
    var sv2: rdar38642201_s = rdar38642201_s { fieldName: 12 };
    if (rdar38642201_callee(sv.fieldName, sv2.fieldName) != 23) { bad += 1; }
    if (PR40286_1_fn(20) != 20) { bad += 1; }
    if (PR40286_2_fn(20) != 40) { bad += 1; }
    if (PR40286_3_fn(20) != 20) { bad += 1; }
    if (PR40286_4_fn(20) != 60) { bad += 1; }
    return bad;
}
fn c11Generic_like(arg: i32) -> i32 { return banana(); }
fn overloadable_like(a: i32) -> i32 { return a; }
fn PR40286_1_fn(the_value: i32) -> i32 {
    var the_walue: i32 = the_value;
    return PR40286_g(the_walue, 0);
}
fn PR40286_2_fn(the_value: i32) -> i32 {
    var the_walue: i32 = the_value;
    return PR40286_h(the_value, the_walue, 0);
}
fn PR40286_3_fn(the_value: i32) -> i32 {
    var the_walue: i32 = the_value;
    return PR40286_h(the_walue, 0, 0);
}
fn PR40286_4_fn(the_value: i32) -> i32 {
    var the_walue: i32 = the_value;
    return PR40286_h(the_value, the_value, the_walue);
}
