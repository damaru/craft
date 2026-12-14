// source: refs/rust/src/llvm-project/clang/test/C/drs/dr5xx.c
// tags: dr c89 c99 c11 c17 c23
// review: ok
// c-note: upstream (WG14 DR502) declares two structs about flexible array
// members: struct s has an anonymous struct {int i;} plus int a[] (valid,
// the flexible member may sit beside anonymous members), and struct t has
// int i plus an anonymous struct {int a[];} (invalid GNU extension). SafeC
// has no flexible array members and no anonymous struct members, and array
// fields in structs do not lower (E600-slice / non-constant initializer),
// so both shapes are flattened to scalar descriptors: s keeps the anonymous
// member's i promoted to a named field i plus an i32 field a holding the
// flexible array's extent slot, and t keeps i plus the same i32 a slot.
// The c89only/flexible-array warnings have no SafeC counterpart and are
// dropped for an ok_ file. Block-scoped types are E399, so both structs are
// item-level. main added (C has none).
struct s { i: i32, a: i32 }
struct t { i: i32, a: i32 }

fn dr502() -> i32 {
    var bad: i32 = 0;
    var vs: s = s { i: 1, a: 0 };
    if (vs.i != 1) { bad += 1; }
    if (vs.a != 0) { bad += 1; }
    var vt: t = t { i: 2, a: 0 };
    if (vt.i != 2) { bad += 1; }
    if (vt.a != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 { return dr502(); }
