// source: refs/rust/src/llvm-project/clang/test/Sema/varargs-x86-64.c
// tags: sema x86-64
// review: ok
// c-note: upstream -verify matrix over ms_abi/SysV va_start/va_arg misuse.
// SafeC has no va_list, no __builtin_ms_va_*/__builtin_va_* builtins, no ABI
// attributes and no variadic definitions, so va_list becomes i32, ... is
// dropped, every C void function becomes -> i32 returning its summed stub
// result (assigning to a param is E003, so results accumulate in locals),
// and the builtins become stubs: ms_va_start(lst,anchor)->lst+anchor,
// va_start(lst,anchor)->lst+anchor, ms_va_end(lst)->lst, va_arg(lst,ty)->
// lst+ty, va_argvoid(lst)->lst+8 (va_arg void shape made i32). Error/warning
// call shapes are made well formed: f1's const va_list becomes a plain i32
// local args2 (const-array/struct initializer gap avoided by using var);
// f2's ms_va_start in SysV keeps arity; g1's too-many (ap,a,a) becomes
// ms_va_start3(ap,a,a)->lst+a+b and its fixed-args (ap,a) keeps arity; g2's
// non-last anchors (10, a) vs last (b) keep those anchors; g3's float param
// a becomes f32 with va_start anchor ai = (a>0.0)?1:0 computed in place
// (float promotes to i32 descriptor; both (a) and a forms collapse to ai);
// g5's (ap,ap) anchor is ap itself; g6's too-few () becomes ms_va_start_none();
// bar's va_list param authors becomes i32 with ms_va_start(authors,authors);
// g7's assign-to-va_arg and &va_arg rvalues become r += va_arg(ap,1) and a
// plain va_arg(ap,2) value in x (no ptr/address-of lowering); g8's va_arg
// void becomes va_argvoid(ap); g9's type args float/enum E/short/char become
// ty codes 2/3/4/5 with E kept as enum E {x,y,z} (explicit discriminants
// -1/2/10000 dropped by emitter, implicit order used) and __builtin_va_arg
// calls kept as va_arg(args, code); g10's va_start in Win64 keeps arity.
// main added for run mode (C test has none) and returns bad==0 iff each
// function returns its stub sum for the chosen args.
enum E { x, y, z }

fn ms_va_start(lst: i32, anchor: i32) -> i32 {
    return lst + anchor;
}

fn ms_va_start3(lst: i32, a: i32, b: i32) -> i32 {
    return lst + a + b;
}

fn ms_va_start_none() -> i32 {
    return 0;
}

fn ms_va_end(lst: i32) -> i32 {
    return lst;
}

fn va_start(lst: i32, anchor: i32) -> i32 {
    return lst + anchor;
}

fn va_arg(lst: i32, ty: i32) -> i32 {
    return lst + ty;
}

fn va_argvoid(lst: i32) -> i32 {
    return lst + 8;
}

fn f1() -> i32 {
    var args2: i32 = 0;
    var r: i32 = 0;
    r += va_arg(args2, 1);
    return r;
}

fn f2(a: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += ms_va_start(ap, a);
    r += ap;
    r += a;
    return r;
}

fn g1(a: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += ms_va_start3(ap, a, a);
    r += ms_va_start(ap, a);
    return r;
}

fn g2(a: i32, b: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += ms_va_start(ap, 10);
    r += ms_va_start(ap, a);
    r += ms_va_start(ap, b);
    return r;
}

fn g3(a: f32) -> i32 {
    var ap: i32 = 0;
    var ai: i32 = 0;
    if (a > 0.0) { ai = 1; }
    else { ai = 0; }
    var r: i32 = 0;
    r += ms_va_start(ap, ai);
    r += ms_va_start(ap, ai);
    return r;
}

fn g5() -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += ms_va_start(ap, ap);
    return r;
}

fn g6(a: i32) -> i32 {
    var r: i32 = 0;
    r += ms_va_start_none();
    r += a;
    return r;
}

fn bar(authors: i32) -> i32 {
    var r: i32 = 0;
    r += ms_va_start(authors, authors);
    r += va_arg(authors, 1);
    r += ms_va_end(authors);
    return r;
}

fn g7(a: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += ms_va_start(ap, a);
    r += va_arg(ap, 1);
    var x: i32 = va_arg(ap, 2);
    r += x;
    r += ms_va_end(ap);
    return r;
}

fn g8(a: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += ms_va_start(ap, a);
    r += va_argvoid(ap);
    r += ms_va_end(ap);
    return r;
}

fn g9(args: i32) -> i32 {
    var ex: i32 = E.x as i32;
    var r: i32 = 0;
    r += va_arg(args, 2);
    r += va_arg(args, 3);
    r += ex;
    r += va_arg(args, 4);
    r += va_arg(args, 5);
    return r;
}

fn g10(a: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += va_start(ap, a);
    r += ap;
    r += a;
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f1() != 1) { bad += 1; }
    if (f2(10) != 20) { bad += 1; }
    if (g1(3) != 9) { bad += 1; }
    if (g2(100, 7) != 117) { bad += 1; }
    if (g3(1.5) != 2) { bad += 1; }
    if (g5() != 0) { bad += 1; }
    if (g6(4) != 4) { bad += 1; }
    if (bar(5) != 21) { bad += 1; }
    if (g7(10) != 13) { bad += 1; }
    if (g8(10) != 18) { bad += 1; }
    if (g9(0) != 14) { bad += 1; }
    if (g10(10) != 20) { bad += 1; }
    return bad;
}
