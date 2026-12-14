// source: refs/rust/src/llvm-project/clang/test/Sema/embed_compound_literal.c
// tags: sema c23
// review: fixed arrays are const items and the three pointer initialisers moved into main inside unsafe (E401)
// c-note: expected-no-diagnostics upstream. The C test embeds the source file
// itself into array compound literals with #embed (char[], int[], int[30]
// limit(30)) and initialises file-scope pointers to them. SafeC has no #embed
// and no preprocessor, so the arrays are declared as read-only `const` items
// with small literal contents standing in for the embedded bytes and the
// limit(30) array keeps its [30]i32 type; the pointer initialisers move into
// main inside `unsafe` (writing a `var` global needs it, E401). The pointers
// still use raw_ptr, which checks but does not lower (undefined sc_F7raw_ptr),
// so the program does not build yet.
const embed_bytes: [4]u8 = [47, 47, 32, 115];

var p1: ptr u8 = null;

const int_bytes: [1]i32 = [0x2f2f2020 as i32];

var p2: ptr i32 = null;

const int30: [30]i32 = [0, ..];

var p3: ptr i32 = null;

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe { p1 = raw_ptr(embed_bytes); }
    unsafe { p2 = raw_ptr(int_bytes); }
    unsafe { p3 = raw_ptr(int30); }
    return bad;
}
