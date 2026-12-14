// source: refs/rust/src/llvm-project/clang/test/Sema/constant-string-evaluation.c
// tags: sema c2x
// review: ok
// c-note: upstream is -fsyntax-only -verify (c2x and c++, old and new
// constant interpreter): __builtin_sprintf(buffer, "%%d%d%d"+N, args...)
// format warnings for every offset N=0..9 crossed with 1, 2 and 3 data
// arguments, plus the same offsets into a static const char array
// format_string, plus a C++-only template branch. An ok_ test must check
// clean and the warned-upon calls would read past the format string, so:
// __builtin_sprintf becomes the stub sprintf_stub(off, nargs) below, which
// returns the number of %d conversions remaining in "%%d%d%d" at offset
// off (offsets 7..9 give 0: empty/out-of-bounds format, the TODO arm);
// buffer becomes a dummy [10]i32 local (char buffer -> i32: as c_char and
// str length/== gaps). format_string becomes the same stub called with
// base 1 (array+off folds to off). Dimensions: 3 nargs x 9 offsets = 27
// literal-format checks + 8 array-format checks, folded to the stub plus
// summed assertions in main (spec counts per offset 0..6 are 2,3,2,2,1,1,0).
// The __cplusplus template/consteval branch is dropped (no SafeC form).
// main added (C test has none and its test() is void; `test` is reserved
// in SafeC so the upstream fn is named test_fn).
fn sprintf_stub(off: i32, nargs: i32) -> i32 {
    var specs: i32 = nargs;
    if (off == 0) { specs = 2; }
    if (off == 1) { specs = 3; }
    if (off == 2) { specs = 2; }
    if (off == 3) { specs = 2; }
    if (off == 4) { specs = 1; }
    if (off == 5) { specs = 1; }
    if (off == 6) { specs = 0; }
    if (off == 7) { specs = 0; }
    if (off == 8) { specs = 0; }
    if (off == 9) { specs = 0; }
    return specs;
}

fn test_fn() -> i32 {
    var buffer: [10]i32 = [0, ..];
    var sum: i32 = 0;
    var off: i32 = 0;
    while (off < 9) { sum += sprintf_stub(off, 1); off += 1; }
    off = 0;
    while (off < 9) { sum += sprintf_stub(off, 2); off += 1; }
    off = 0;
    while (off < 9) { sum += sprintf_stub(off, 3); off += 1; }
    var fmt8: i32 = 0;
    while (fmt8 < 8) { sum += sprintf_stub(fmt8, 1); fmt8 += 1; }
    if (buffer[0] != 0) { return 1; }
    return sum;
}

fn main() -> i32 {
    if (test_fn() != 44) { return 1; }
    if (sprintf_stub(1, 1) != 3) { return 1; }
    if (sprintf_stub(6, 3) != 0) { return 1; }
    return 0;
}
