// source: refs/rust/src/llvm-project/clang/test/Sema/PR2727.c
// tags: sema
// review: fixed the c-note records that sizeof blocks the emitter (E600-slice)
// c-note: `sizeof (int[x])` is the size of a VLA, a runtime value x * sizeof(int).
// SafeC's sizeof takes a type and needs a compile-time array length (E300/E511
// for [x]i32), so the VLA extent is written as the equivalent arithmetic
// x * sizeof(i32). x is assumed non-negative as in the C test. No
// sizeof form lowers yet (E600-slice, known emitter gap), so the file
// checks but does not build; the area is check mode. fn main is not added
// because upstream is -fsyntax-only and `f` needs no program (C has none).
fn f(x: i32) -> usize {
    return (x as usize) * sizeof(i32);
}
