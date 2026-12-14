// source: refs/rust/src/llvm-project/clang/test/Sema/code_align_ast.c
// tags: sema attributes
// review: fixed widened a1/a2 to [128]i32 so the 0..127 loops are in bounds; noted the `while (true)` emitter gap ISS-183
// c-note: expected-no-diagnostics upstream. The C test only checks that
// [[clang::code_align(N)]] attributes on statements appear in the AST dump.
// SafeC has no attributes, so they are dropped and every loop is the plain C
// loop; the C++ template half is not translated (the RUN line is C++ only).
// a1/a2 are widened from int[10] to [128]i32 because the upstream loops index
// up to 127 (upstream writes past the end of the array, UB, but the file is
// only ever AST-dumped); the do/while is `while (true) { ... if (!c) break; }`.
// Known emitter gap: that `while (true)` emits `true` without including
// <stdbool.h>, so `safec build` fails (ISS-183; the area is in check mode).
fn bar(x: i32) -> void {
}

fn code_align() -> void {
    var a1: [128]i32 = [0, ..];
    var a2: [128]i32 = [0, ..];
    for (var p: i32 = 0; p < 128; p += 1) {
        a2[p] = 0;
        a1[p] = a2[p];
    }

    var i: i32 = 0;
    while (i < 30) {
        a1[i] += 3;
        i += 1;
    }

    for (var i2: i32 = 0; i2 < 128; i2 += 1) {
        for (var j: i32 = 0; j < 128; j += 1) {
            a1[i2] += a1[j];
        }
    }

    for (var I: i32 = 0; I < 128; I += 1) { bar(I); }

    var b: i32 = 10;
    while (true) {
        b = b + 1;
        if (!(b < 20)) { break; }
    }
}
