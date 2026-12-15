// q: Q2
// flags: -I tests/modules/g_include_I/inc -I compiler/tests/modules/g_include_I/inc
// E2g: `extra.sc` is not beside this unit; it is found through an -I
// directory, searched after the including unit's own directory.
include("extra.sc");

fn f() -> i32 {
    return extra();
}
