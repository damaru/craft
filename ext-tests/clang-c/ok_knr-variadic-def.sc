// source: refs/rust/src/llvm-project/clang/test/Sema/knr-variadic-def.c
// tags: sema
// review: ok
// c-note: upstream is -verify for a K&R variadic definition `int test(fmt)
// char *fmt; { va_start... return a!=foo; }` plus an unprototyped exit() and
// main(argc,argv). SafeC has no K&R definitions, no va_list/va_start/va_arg,
// and str has no ==, so the shape is kept with integers: the char* foo becomes
// an i32 id (1), the named first parameter fmt is the i32 argument, the
// variadic char* argument a becomes the second i32 argument, and `a != foo`
// is an integer compare; a local named `test` is reserved in SafeC so the
// function is `chk`. The exit() prototype is dropped (main returns the
// result instead) and the C main is made well-formed, adding its SafeC main
// returning 0. The upstream main called exit(test("",foo)) i.e.
// exit(a!=foo) with a=foo, hence 0; the SafeC main returns 0 likewise.
fn chk(fmt: i32, a: i32) -> i32 {
    var x: i32 = 0;
    if (a != 1) { x = 1; }
    return x;
}
fn main() -> i32 {
    var r: i32 = chk(0, 1);
    if (r != 0) { return 1; }
    return 0;
}
