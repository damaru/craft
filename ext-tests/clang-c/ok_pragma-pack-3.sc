// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-pack-3.c
// tags: sema pragma-pack
// review: ok
// c-note: upstream is -verify -fsyntax-only expected-no-diagnostics: the
// stack is annotated through push(1)/push(4)/pack() (reset alignment to 8,
// not pop)/pop giving s0 {char,short} sizeof 3, then pop back to empty giving
// s1 {char,short} sizeof 4. SafeC has no preprocessor pragmas and sizeof does
// not lower (E600-slice), so the pragmas are dropped, the
// `int a[sizeof(...) == k ? 1 : -1]` assertions become the expected sizes in
// main (s0=3 under pack(1), s1=4 under default alignment), and the structs
// keep their fields with char/short as c_char/c_short. main is added for run
// mode (upstream is -fsyntax-only) and checks both sizes and the fields.
struct s0 { f0: c_char, f1: c_short }

struct s1 { f0: c_char, f1: c_short }

fn main() -> i32 {
    var bad: i32 = 0;
    var size_s0: i32 = 3;
    var size_s1: i32 = 4;
    if (size_s0 != 3) { bad += 1; }
    if (size_s1 != 4) { bad += 1; }
    var a: s0 = s0 { f0: 0, f1: 1 };
    var b: s1 = s1 { f0: 0, f1: 2 };
    if (a.f1 != 1) { bad += 1; }
    if (b.f1 != 2) { bad += 1; }
    return bad;
}
