// source: refs/rust/src/llvm-project/clang/test/Sema/attr-weak.c
// tags: sema
// review: fixed E401 migration: 9 read-only globals `g0`, `g1`, `g2`, ... (+6 more) became const; earlier review: g4 returns int upstream, corrected from void to i32
// c-note: upstream is -verify on weak/weak_import: weak on extern
// decls f0/g0/f2/g2 is accepted, weak_import on a definition warns
// (g3/g4/g5), weak/weak_import on struct types s0/s1 warns, weak on
// static f/x errors (internal linkage), weak_import on already
// defined C/C2 warns, weak on pr14946_x/pr14946_f errors (static
// precedent gives internal linkage). SafeC has no weak attributes,
// so they are all dropped and every case is a plain item with the
// same name: extern decls become definitions (f0/g0/f2/g2 return /
// hold 0), s0/s1 are empty structs in C so they get a dummy i32 field
// (empty structs fail), static f/x keep their values as plain vars,
// and the duplicate extern decls of C/C2/pr14946_* collapse to one
// definition each. g4 keeps its int return. main is added for run mode; the C test has
// none.
fn f0() -> i32 { return 0; }

const g0: i32 = 0;
const g1: i32 = 0;

fn f2() -> i32 { return 0; }

const g2: i32 = 0;
const g3: i32 = 0;

fn g4() -> i32 { return 0; }
fn g5() -> void { }

struct s0 { x: i32 }
struct s1 { x: i32 }

const f_slot: i32 = 0;
const x_slot: i32 = 0;

const C: i32 = 0;
const C2: i32 = 0;

const pr14946_x: i32 = 0;

fn pr14946_f() -> void { }

fn main() -> i32 {
    var a: s0 = s0 { x: 1 };
    var b: s1 = s1 { x: 2 };
    pr14946_f();
    if (a.x != 1) { return 1; }
    if (b.x != 2) { return 2; }
    return g0 + g1 + g2 + g3 + f_slot + x_slot + C + C2 + pr14946_x + f0() + f2();
}
