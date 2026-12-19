// q: Q204
// Each item attribute lowers through the GCC/Clang `__attribute__` forms
// (`inline` is C99), `target_features` becomes `target(...)`, and the build
// report lists each target-extension attribute.  The hints cold and hot are
// dropped with a note only on a family without them.
// run: 37
use io = cinclude("stdio.h");

pragma(inline)
fn f_inline(x: i32) -> i32 { return x + 1; }
pragma(noinline)
fn f_noinline(x: i32) -> i32 { return x + 2; }
pragma(cold)
fn f_cold(x: i32) -> i32 { return x + 3; }
pragma(hot)
fn f_hot(x: i32) -> i32 { return x + 4; }
pragma(section(".sc_m6c1_text"))
fn f_section(x: i32) -> i32 { return x + 5; }
pragma(weak)
fn f_weak(x: i32) -> i32 { return x + 6; }
pragma(used)
fn f_used(x: i32) -> i32 { return x + 7; }
pragma(target_features("sse2", "sse3"))
fn f_features(x: i32) -> i32 { return x + 9; }

fn main() -> i32 {
    var acc: i32 = f_inline(0) + f_noinline(0) + f_cold(0) + f_hot(0);
    acc = acc + f_section(0) + f_weak(0) + f_used(0);
    acc = acc + unsafe { f_features(0) };
    io.printf("%d\n", acc);
    return 0;
}
