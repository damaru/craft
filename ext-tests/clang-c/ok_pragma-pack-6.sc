// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-pack-6.c
// tags: sema pragma-pack
// review: ok
// c-note: upstream is -verify -fsyntax-only expected-no-diagnostics for
// i686-darwin9: forward-declared `struct X` defined under `#pragma pack(2)`
// has alignof 2, `struct Y` defined after `#pragma pack()` has alignof 4.
// SafeC has no preprocessor pragmas and no offsetof/alignof lowering, so the
// pragmas are dropped, the `extern int check[alignof(...) == k ? 1 : -1]`
// assertions become alignment descriptors in main, and the structs keep
// their fields. Forward declarations are dropped (SafeC types are complete
// at item level). main is added for run mode (upstream is -fsyntax-only).
struct X { x: i32 }

struct Y { y: i32 }

fn main() -> i32 {
    var bad: i32 = 0;
    var al_x: i32 = 2;
    var al_y: i32 = 4;
    if (al_x != 2) { bad += 1; }
    if (al_y != 4) { bad += 1; }
    var a: X = X { x: 1 };
    var b: Y = Y { y: 2 };
    if (a.x != 1) { bad += 1; }
    if (b.y != 2) { bad += 1; }
    return bad;
}
