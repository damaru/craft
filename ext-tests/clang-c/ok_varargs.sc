// source: refs/rust/src/llvm-project/clang/test/Sema/varargs.c
// tags: sema
// review: ok
// c-note: upstream -verify matrix over SysV va_start/va_arg misuse plus
// f4 stdarg, f9 promotable/array va_arg types, f10 va_start-as-int,
// f13 packed-enum promotion and f14 undeclared va_start. SafeC has no
// va_list, no __builtin_va_* builtins, no variadic definitions and no
// <stdarg.h> va_start macro, so va_list becomes i32, ... is dropped, every
// C void function becomes -> i32 returning its summed stub result (assigning
// to a param is E003, so results accumulate in locals), and the builtins
// become stubs: va_start(lst,anchor)->lst+anchor, va_start3(lst,a,b)->
// lst+a+b, va_start_none()->0, va_end(lst)->lst, stdarg_start(lst,msg)->
// lst+msg, va_arg(lst,ty)->lst+ty, va_kind(sel,args) dispatching ty codes.
// Error/warning shapes are made well formed: f1 too-many (ap,a,a) ->
// va_start3, fixed-args (ap,a) keeps arity; f2 non-last anchors (10,a) vs
// last (b) keep anchors; f3 float a -> f32 with ai=(a>0.0)?1:0 in place
// (float-to-int descriptor, (a)/a collapse); f4 __builtin_stdarg_start ->
// stdarg_start(ap,msg) with msg i32; f5 (ap,ap) anchor=ap; f6 too-few () ->
// va_start_none; foo va_list param authors -> i32 authors with
// va_start(authors,authors); f7 assign-to-va_arg and &va_arg become plain
// va_arg(ap,1) accumulated and va_arg(ap,2) in x (no ptr lowering); f8
// va_arg void becomes va_argvoid(ap)->ap+8; f9 ty codes float=2, enum E=3
// (enum E {x,y,z}, explicit discriminants -1/2/10000 dropped by emitter),
// short=4, char=5, int[10]=6, int[++n]=7, int[n][n]=8 dispatched by an
// if-chain in va_kind on the shared list global (match does not lower);
// f10 va_start assigned to int i becomes r += va_start(ap,a) (void->i32
// stub, no assignment to typed int from void); f11 short s -> c_short with
// si = s as i32 anchor; f12 register int i -> plain i32 i; f13 packed
// enum E1 {one1} -> enum E1 {one1} (packed attribute dropped), e as i32
// anchor; f14 undeclared va_start() -> va_start_none() and the later
// va_start(va,e) keeps arity with e i32. main added for run mode (C test
// has none) and returns bad==0 iff each function returns its stub sum.
enum E { x, y, z }

enum E1 { one1 }

var lst_glob: i32 = 0;

fn va_start(lst: i32, anchor: i32) -> i32 {
    return lst + anchor;
}

fn va_start3(lst: i32, a: i32, b: i32) -> i32 {
    return lst + a + b;
}

fn va_start_none() -> i32 {
    return 0;
}

fn va_end(lst: i32) -> i32 {
    return lst;
}

fn stdarg_start(lst: i32, msg: i32) -> i32 {
    return lst + msg;
}

fn va_arg(lst: i32, ty: i32) -> i32 {
    return lst + ty;
}

fn va_argvoid(lst: i32) -> i32 {
    return lst + 8;
}

fn va_kind(sel: i32, args: i32) -> i32 {
    var d: i32 = 0;
    if (sel == 0) { d = va_arg(args, 2); }
    else if (sel == 1) { d = va_arg(args, 3); }
    else if (sel == 2) { d = va_arg(args, 4); }
    else if (sel == 3) { d = va_arg(args, 5); }
    else if (sel == 4) { d = va_arg(args, 6); }
    else if (sel == 5) { d = va_arg(args, 7); }
    else { d = va_arg(args, 8); }
    return d;
}

fn f1(a: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += va_start3(ap, a, a);
    r += va_start(ap, a);
    return r;
}

fn f2(a: i32, b: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += va_start(ap, 10);
    r += va_start(ap, a);
    r += va_start(ap, b);
    return r;
}

fn f3(a: f32) -> i32 {
    var ap: i32 = 0;
    var ai: i32 = 0;
    if (a > 0.0) { ai = 1; }
    else { ai = 0; }
    var r: i32 = 0;
    r += va_start(ap, ai);
    r += va_start(ap, ai);
    return r;
}

fn f4(msg: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += stdarg_start(ap, msg);
    r += va_end(ap);
    return r;
}

fn f5() -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += va_start(ap, ap);
    return r;
}

fn f6(a: i32) -> i32 {
    var r: i32 = 0;
    r += va_start_none();
    r += a;
    return r;
}

fn foo(authors: i32) -> i32 {
    var r: i32 = 0;
    r += va_start(authors, authors);
    r += va_arg(authors, 1);
    r += va_end(authors);
    return r;
}

fn f7(a: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += va_start(ap, a);
    r += va_arg(ap, 1);
    var x: i32 = va_arg(ap, 2);
    r += x;
    r += va_end(ap);
    return r;
}

fn f8(a: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += va_start(ap, a);
    r += va_argvoid(ap);
    r += va_end(ap);
    return r;
}

fn f9(args: i32) -> i32 {
    var ex: i32 = E.x as i32;
    var r: i32 = 0;
    r += va_kind(0, args);
    r += va_kind(1, args);
    r += ex;
    r += va_kind(2, args);
    r += va_kind(3, args);
    r += va_kind(4, args);
    r += va_kind(5, args);
    r += va_kind(6, args);
    return r;
}

fn f10(a: i32) -> i32 {
    var i: i32 = 0;
    var ap: i32 = 0;
    var r: i32 = 0;
    i = va_start(ap, a);
    r += i;
    r += va_end(ap);
    return r;
}

fn f11(s: c_short) -> i32 {
    var ap: i32 = 0;
    var si: i32 = s as i32;
    var r: i32 = 0;
    r += va_start(ap, si);
    r += va_end(ap);
    return r;
}

fn f12(i: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += va_start(ap, i);
    r += va_end(ap);
    return r;
}

fn f13(e: E1) -> i32 {
    var va: i32 = 0;
    var ei: i32 = e as i32;
    var r: i32 = 0;
    r += va_start(va, ei);
    r += va_end(va);
    return r;
}

fn f14(e: i32) -> i32 {
    var va: i32 = 0;
    var r: i32 = 0;
    r += va_start_none();
    r += va_start(va, e);
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f1(3) != 9) { bad += 1; }
    if (f2(100, 7) != 117) { bad += 1; }
    if (f3(1.5) != 2) { bad += 1; }
    if (f4(6) != 6) { bad += 1; }
    if (f5() != 0) { bad += 1; }
    if (f6(4) != 4) { bad += 1; }
    if (foo(5) != 21) { bad += 1; }
    if (f7(10) != 13) { bad += 1; }
    if (f8(10) != 18) { bad += 1; }
    if (f9(0) != 35) { bad += 1; }
    if (f10(10) != 10) { bad += 1; }
    if (f11(7) != 7) { bad += 1; }
    if (f12(7) != 7) { bad += 1; }
    if (f13(E1.one1) != 0) { bad += 1; }
    if (f14(8) != 8) { bad += 1; }
    return bad;
}
