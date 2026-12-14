// source: refs/rust/src/llvm-project/clang/test/Parser/recovery.c
// tags: parser
// review: fixed E401/ISS-173 migration: the array global test2241 and the struct global Aglob stay var (ISS-186/ISS-181) and are read inside statement-form `unsafe { }`
// c-note: upstream is a parse-recovery grab-bag (PR2241 malformed float
// literals 1e/1ee0 in `float test2241[2]`, PR2692 va_list without a header,
// PR3172 extraneous closing brace, struct member errors, extra `)`, a
// mismatched `char (((( *X x ] ))))` declarator, undeclared &BADIDENT in an
// aggregate initialiser, `[10]` as a statement, an incomplete forward struct
// dereferenced, missing semicolons, an unknown typedef name intptr, and a
// `2:` label-like token). SafeC rejects all of that, and an ok_ file must
// check and run, so every ill-formed fragment is kept in well-formed shape
// with the error dropped: the float array gets valid literals (literal casts like `1.0 as f32` are E314, so the float compare drops the cast), the
// function-pointer-taking f (char**/variadic) keeps its (int, int) shape via
// plain i32 params with the va_arg call dropped (assigning param is E003, so
// it returns 0 instead; varargs do not lower), the anonymous struct gets the
// name AnonX and `x.hello` becomes `x.i`, the extra `)` is dropped, the
// broken declarator becomes a plain fn returning the char**-as-i32, &BADIDENT
// becomes 0 (struct Sptrs X field is i32, not a pointer -- ptr globals/derefs
// do not lower), `[10]` becomes a plain statement, the forward struct
// becomes a named dummy struct ForwardT whose field a is read, missing
// semicolons are added, intptr becomes a real alias intptr_talias used by bar,
// and `2:` becomes a plain assignment. Labels/goto are unused. fn main
// added (the C test has none) exercising the kept functions and returning 0.
// Note: function named test -> testfn (C `test` is reserved in SafeC); the
// va_list identifier is dropped (no variadic lowering).
struct AnonX { i: i32 }
struct Sptrs { X: i32, Y: i32 }
struct ForwardT { a: i32 }
type intptr_talias = i32;

var test2241: [2]f32 = [1.0, 2.0];
var Aglob: Sptrs = Sptrs { X: 0, Y: 0 };

fn f(g: i32, p: i32) -> i32 {
    var s: i32 = 0;
    return s;
}

fn testfn(a: i32) -> i32 {
    var x: AnonX = AnonX { i: 0 };
    var bad: i32 = 0;
    if (x.i != 0) {
        bad += 1;
        if (testfn(0) != 0) {
            bad += 1;
        }
    } else {
        var dummy: i32 = 0;
    }
    if (x.i == 0) {
        var dummy2: i32 = 0;
    } else {
        if (testfn(0) != 0) {
            bad += 1;
        }
    }
    if ((x.i == 0)) {
        var dummy3: i32 = 0;
    } else {
        if (testfn(0) != 0) {
            bad += 1;
        }
    }
    return bad;
}

fn xdecl(v: i32) -> i32 {
    return v;
}

fn xfunc(v: i32) -> i32 {
    var a: i32 = v;
    return a;
}

fn test6248081() -> i32 {
    var n: i32 = 10;
    return n;
}

fn foo() -> i32 {
    var Xv: i32 = 4;
    return Xv;
}

fn test9045701(x: i32) -> i32 {
    var nv: i32 = 0;
    return nv;
}

fn bar(v: intptr_talias) -> i32 {
    return v;
}

fn test1() -> i32 {
    var xv: i32 = 2;
    var yv: i32 = xv;
    var zv: i32 = yv;
    return zv;
}

fn test2(x: i32) -> i32 {
    var nv: i32 = 0;
    return nv;
}

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe {
        if (test2241[0] != 1.0) {
            bad += 1;
        }
    }
    if (f(1, 2) != 0) {
        bad += 1;
    }
    if (testfn(0) != 0) {
        bad += 1;
    }
    if (xdecl(5) != 5) {
        bad += 1;
    }
    if (test6248081() != 10) {
        bad += 1;
    }
    if (foo() != 4) {
        bad += 1;
    }
    if (bar(3) != 3) {
        bad += 1;
    }
    if (test1() != 2) {
        bad += 1;
    }
    unsafe {
        if (Aglob.X != 0) {
            bad += 1;
        }
    }
    var fv: ForwardT = ForwardT { a: 7 };
    if (fv.a != 7) {
        bad += 1;
    }
    return bad;
}
