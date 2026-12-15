// expect: E300 line 12
// expect: E300 line 17
// flags: -I tests/cinclude/inc -I compiler/tests/cinclude/inc
// q: Q65 Q86
// Q86: the two `free` names are different functions.  Unqualified `free` is
// the SafeC prelude builtin: "builtin 'free' expects an own(T) pointer".
// Qualified `cf.free` is the C foreign `void free(void *p)` mapped to
// The ptr(void) parameter is E300 "cannot unify 'ptr(c_int)' with 'ptr(void)'".
use cf = cinclude("funcs.h");

fn c_foreign(p: ptr(c_int)) -> void {
    cf.free(p);
}

fn prelude_builtin() -> void {
    var buf: [4]u8 = [0, 0, 0, 0];
    free(buf);
}
