// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3622.c
// tags: conformance c2y c23 c17 c11
// review: fixed static_var3622 write and read wrapped in unsafe (ISS-173)
// c-note: upstream is -verify for WG14 N3622 (calling a static
// function / using a static variable from an extern inline function
// is no longer a constraint in C2y): static_func is called and
// static_var is set to 12 inside extern inline test(), with only
// pre-C2y ped/compat warnings expected. SafeC: `test` is reserved so
// the extern inline function is named test3622 (and the static
// helpers get the 3622 suffix), inline/extern linkage spellings have
// no form and are dropped, and the file-scope static var is an
// ordinary item-level var. main is added (upstream C has none) and
// checks static_var == 12 after the call.
// c-note: the item-level var globals are read/written inside statement-form unsafe (ISS-173).
var static_var3622: i32 = 0;

fn static_func3622() -> void {}

fn test3622() -> void {
    static_func3622();
    unsafe { static_var3622 = 12; }
}

fn main() -> i32 {
    var bad: i32 = 0;
    test3622();
    unsafe { if (static_var3622 != 12) { bad += 1; } }
    return bad;
}
