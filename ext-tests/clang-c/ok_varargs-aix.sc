// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/varargs-aix.c
// tags: sema powerpc aix
// review: fixed E401: writes/reads of `ap` and `ap_struct` wrapped in a statement-form `unsafe { }` block
// c-note: expected-no-diagnostics upstream on powerpc{,64}-ibm-aix:
// `extern __builtin_va_list ap;` and `extern char *ap;` coexist because on
// AIX va_list is an array type distinct from char*. SafeC has no va_list, no
// extern declarations and no pointer globals that lower, so the two externs
// become single item-level vars modelling the two distinct types: ap_struct
// (va_list array/struct descriptor, i32) and ap (char* descriptor, i32).
// Pointers do not lower (local/global ptr gap), so char* is i32 here, and
// the distinct-name rule is preserved by keeping two separate globals.
// main is added for run mode (C test has none): it writes distinct values
// to the two globals, reads them back, and returns bad==0 iff the values
// round-trip independently (4 and 9).
var ap: i32 = 0;
var ap_struct: i32 = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe {
        ap = 4;
        ap_struct = 9;
        if (ap != 4) { bad += 1; }
        if (ap_struct != 9) { bad += 1; }
        if (ap == ap_struct) { bad += 1; }
    }
    return bad;
}
