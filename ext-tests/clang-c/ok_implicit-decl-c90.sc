// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-decl-c90.c
// tags: sema c90
// review: fixed fn-pointer globals stay var (E511) and are called inside statement-form unsafe
// c-note: upstream (-std=c90 -verify) exercises C90 implicit function
// declarations and their scope: g()/h() called or taken as values inside
// functions/statement expressions/switch arms, uses of g/h after the
// block where they were implicitly declared (expected errors), a
// conflicting later `float g(void);` declaration (expected error),
// gnu statement expressions ({ ...; }), and PR34822 block-scope extern
// variables colliding with function names. SafeC has no implicit
// declarations: g and h are ordinary declared stub functions returning
// distinct codes (g -> 7, h -> 9) defined once, so every former error
// use becomes a well-formed call/value; function-pointer locals become
// fn-ptr locals initialised to the stubs (the shape is kept, the
// undeclared-identifier errors are dropped); the statement expression
// is sequenced into statements; the switch keeps its C arms (g() call
// before case 0 unreachable-in-C shape becomes a match arm body);
// PR34822 becomes counter stubs: sizeof(PR34822_foo()) is the constant
// 4 (sizeof does not lower, E600-slice), the extern-vs-function
// redefinitions become plain i32 locals foo_v/bar_v; file-scope
// `int (*p)(void) = g` becomes a fn-ptr global initialised to the stub.
// Assigning to a parameter is E003, so `x = g() + 1` returns through a
// renamed local instead (t0/t1 take the value and compute locally).
// Added main for run mode (upstream has none).
fn g_stub() -> i32 { return 7; }
fn h_stub() -> i32 { return 9; }
fn explicit_decl_stub() -> i32 { return 3; }

var p_glob: () -> i32 = g_stub;
var q_glob: () -> i32 = h_stub;

fn t0(x: i32) -> i32 {
    var local_x: i32 = x;
    var p: () -> i32 = g_stub;
    if (local_x > 0) {
        local_x = g_stub() + 1;
    }
    var r: i32 = p();
    if (local_x < 0) {
        r = r + h_stub();
    }
    r = p() + explicit_decl_stub();
    return local_x + r;
}

fn t1(x: i32) -> i32 {
    var p: () -> i32 = g_stub;
    var local_x: i32 = x;
    var r: i32 = 0;
    match (local_x) {
        0 => {
            local_x = h_stub() + 1;
            r = local_x;
        }
        1 => {
            r = p() + h_stub();
        }
        default => {
            r = g_stub();
        }
    }
    r = r + p() + h_stub() + explicit_decl_stub();
    return r;
}

fn t2(x: i32) -> i32 {
    var local_x: i32 = x;
    var y: i32 = 0;
    if (local_x > 0) {
        local_x = g_stub() + 1;
    }
    y = 2 * local_x;
    var p: () -> i32 = g_stub;
    y = y + p();
    return y;
}

fn pr34822() -> i32 {
    var foo_v: i32 = 4;
    var bar_v: i32 = 0;
    return foo_v + bar_v;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (t0(1) != 18) { bad += 1; }
    if (t1(0) != 29) { bad += 1; }
    if (t2(1) != 23) { bad += 1; }
    if (pr34822() != 4) { bad += 1; }
    unsafe {
        if (p_glob() != 7) { bad += 1; }
        if (q_glob() != 9) { bad += 1; }
    }
    return bad;
}
