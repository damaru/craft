// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-section-invalid.c
// tags: sema pragma-section
// review: fixed E401/ISS-173 migration: read-only globals a,b became const
// c-note: upstream expects one error: `#pragma data_seg(".my_const")` on
// x86_64-apple-darwin needs a Mach-O "segment,section" specifier, while
// `"__THINGY,thingy"` is valid. SafeC has no section pragmas, so the
// pragmas are dropped; an ok_ file cannot keep the expected error, so the
// two globals are kept well formed (a=1 under the invalid spelling, b=1
// under the valid one) and their values checked in main. main is added for
// run mode (upstream is -fsyntax-only -verify).
const a: i32 = 1;

const b: i32 = 1;

fn main() -> i32 {
    var bad: i32 = 0;
    if (a != 1) { bad += 1; }
    if (b != 1) { bad += 1; }
    return bad;
}
