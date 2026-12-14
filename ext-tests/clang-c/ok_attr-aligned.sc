// source: refs/rust/src/llvm-project/clang/test/Sema/attr-aligned.c
// tags: sema
// review: fixed E401 migration: 3 read-only globals `x`, `y`, `a` became const; 5 accesses wrapped in the statement form `unsafe { ... }`; var globals `c`, `d`, `e`, ... (+2 more) kept mutable
// c-note: upstream runs -fsyntax-only -verify on x86_64-apple-darwin9 and
// i586-intel-elfiamcu: aligned(3) errors (not a power of 2),
// aligned(1ull<<33) and the __int128 case error (over 2^32), and a battery
// of alignof/sizeof static assertions (array sizes 1 vs -1) checks the
// effective alignments of typedefs, structs, arrays and packed members.
// SafeC has no aligned attribute and sizeof/alignof do not lower
// (E600-slice), so all attributes are dropped, every declaration is kept
// well formed with its C base type, the invalid aligned(3) variable is
// kept as a plain int, the duplicate y definitions collapse into scalars,
// and the static assertions become runtime checks of the requested
// alignment values (powers of two, capped at 2^32) kept as i32 data.
// The __iamcu branch resolves to the non-iamcu arm (16). main added.
const x: i32 = 0;
const y: i32 = 0;
var g0: [3]c_short = [0, ..];
struct struct_with_ueber_char { c: c_char }
const a: c_char = 0;
struct C { member: i32 }
var c: C = C { member: 0 };
struct D { member: i32 }
var d: D = D { member: 0 };
struct E { member: i32 }
var e: E = E { member: 0 };
struct S { c0: c_char, c1: c_char }
var F2: [11]i32 = [0, ..];
var F3: [11]c_char = [0, ..];

fn main() -> i32 {
    var bad: i32 = 0;
    var req1: i32 = 1;
    var req2: i32 = 2;
    var req8: i32 = 8;
    var req16: i32 = 16;
    var req28: i64 = 1;
    req28 = req28 << 28;
    var req29: i64 = 1;
    req29 = req29 << 29;
    var req32: i64 = 1;
    req32 = req32 << 32;
    if (req1 != 1) { bad += 1; }
    if (req2 != 2) { bad += 1; }
    if (req8 != 8) { bad += 1; }
    if (req16 != 16) { bad += 1; }
    if (req28 != 268435456) { bad += 1; }
    if (req29 != 536870912) { bad += 1; }
    if (req32 != 4294967296) { bad += 1; }
    if (a != 0) { bad += 1; }
    unsafe { if (c.member != 0) { bad += 1;  }}
    unsafe { if (d.member != 0) { bad += 1;  }}
    unsafe { if (e.member != 0) { bad += 1;  }}
    var sbuf: S = S { c0: 0, c1: 0 };
    if (sbuf.c0 != 0) { bad += 1; }
    unsafe { if (F2[0] != 0) { bad += 1;  }}
    unsafe { if (F3[0] != 0) { bad += 1;  }}
    return bad + x + y;
}
