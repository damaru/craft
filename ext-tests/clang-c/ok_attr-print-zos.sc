// source: refs/rust/src/llvm-project/clang/test/Sema/attr-print-zos.c
// tags: sema
// review: fixed E401 migration: 7 read-only globals `p32`, `c32`, `v32`, ... (+4 more) became const
// c-note: upstream is -ast-print -fzos-extensions on s390x-ibm-zos checking
// that __ptr32 address-space qualifiers print in the canonical position of
// each declarator (single, double and triple pointers, const, function
// parameters and returns). SafeC has no address-space qualifiers and
// local/global ptr does not lower, so every __ptr32 pointer type becomes an
// i32 descriptor (0), keeping all ten declarations and their shapes; double
// pointers become i32 pairs packed as base*256+inner. main added; the C
// test is -ast-print with no main.
const p32: i32 = 0;
const c32: i32 = 0;
const v32: i32 = 0;
const q: i32 = 1;
const r: i32 = 0;
const v: i32 = 257;
const z: i32 = 65537;

fn func(p: i32) -> i32 { return 0; }
fn func1(p: i32) -> i32 { return 0; }
fn func2(p: i32) -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (p32 != 0) { bad += 1; }
    if (c32 != 0) { bad += 1; }
    if (v32 != 0) { bad += 1; }
    if (q != 1) { bad += 1; }
    if (r != 0) { bad += 1; }
    if (v != 257) { bad += 1; }
    if (z != 65537) { bad += 1; }
    if (func(0) != 0) { bad += 1; }
    if (func1(0) != 0) { bad += 1; }
    if (func2(0) != 0) { bad += 1; }
    return bad;
}
