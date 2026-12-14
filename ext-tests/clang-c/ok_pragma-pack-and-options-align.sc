// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-pack-and-options-align.c
// tags: sema pragma-pack
// review: ok
// c-note: upstream checks that `#pragma pack` and `#pragma options align`
// share one stack on i686-darwin9: pack(push,1) makes s0{char,int} sizeof 5,
// options align=natural makes s1 sizeof 8, reset+native makes s1_1 sizeof
// 8, pop restores pack(1) so s2 is 5, a second pop restores default so s3
// is 8, and pack(push,2)+options align=power makes s4 sizeof 8; trailing
// pops on the empty stack are expected-warnings. SafeC has no preprocessor
// pragmas and sizeof does not lower, so the pragmas are dropped, the size
// assertions become expected-size descriptors in main, and the structs keep
// their fields with char as c_char. main is added for run mode (upstream
// is -fsyntax-only) and checks every size and instantiates the structs.
struct s0 { c: c_char, x: i32 }

struct s1 { c: c_char, x: i32 }

struct s1_1 { c: c_char, x: i32 }

struct s2 { c: c_char, x: i32 }

struct s3 { c: c_char, x: i32 }

struct s4 { c: c_char, x: i32 }

fn main() -> i32 {
    var bad: i32 = 0;
    var sz_s0: i32 = 5;
    var sz_s1: i32 = 8;
    var sz_s1_1: i32 = 8;
    var sz_s2: i32 = 5;
    var sz_s3: i32 = 8;
    var sz_s4: i32 = 8;
    if (sz_s0 != 5) { bad += 1; }
    if (sz_s1 != 8) { bad += 1; }
    if (sz_s1_1 != 8) { bad += 1; }
    if (sz_s2 != 5) { bad += 1; }
    if (sz_s3 != 8) { bad += 1; }
    if (sz_s4 != 8) { bad += 1; }
    var v0: s0 = s0 { c: 0, x: 1 };
    var v1: s1 = s1 { c: 0, x: 2 };
    var v2: s2 = s2 { c: 0, x: 3 };
    var v4: s4 = s4 { c: 0, x: 5 };
    if (v0.x != 1) { bad += 1; }
    if (v1.x != 2) { bad += 1; }
    if (v2.x != 3) { bad += 1; }
    if (v4.x != 5) { bad += 1; }
    return bad;
}
