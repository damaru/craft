// source: refs/rust/src/llvm-project/clang/test/Sema/warn-conditional-enum-types-mismatch.c
// tags: sema
// review: ok
// c-note: upstream is -verify (-Wenum-compare-conditional): the
// conditional `cond ? A : B` between named enums ro (tag 1) and rw
// (tag 2) warns, while `A : C` (C anonymous, tag 0) and
// `STATUS_SOMETHING_INTERESTING : STATUS_SUCCESS` (two different
// named enums, but deliberately not warned per the file's comment)
// do not. SafeC: `match` lowers now (an or-pattern of literals builds),
// but a conditional over enum values is written as an if-chain here and
// enum discriminants are dropped by the emitter, so conditionals become
// if-chains over (tag, value) i32 pairs: A=(1,16) (0x10), B=(2,255)
// (0xFF), C=(0,26) (0x1A), STATUS_SUCCESS=(3,0), STATUS_FAILURE=(3,1),
// MAX_BASE_STATUS_CODE=(3,2), STATUS_SOMETHING_INTERESTING=(4,1002)
// (implicit order + consts 1000+2; discriminants dropped). The
// warning rule encoded is: both arms named, tags differ, and not
// the STATUS pair (tags 4/3) -- recorded as an explicit exemption
// matching upstream's deliberate false-positive avoidance.
// get_flag/get_flag_anon_enum/foo keep their C shape over if-chains
// and return the chosen value; main is added (upstream has none) and
// checks values plus the warning classification (1/0/0).
fn cond_warns(ta: i32, tb: i32) -> i32 {
    if (ta == 0 || tb == 0) { return 0; }
    if (ta == tb) { return 0; }
    if (ta == 4 && tb == 3) { return 0; }
    if (ta == 3 && tb == 4) { return 0; }
    return 1;
}

fn pick(cond: i32, va: i32, ta: i32, vb: i32, tb: i32) -> i32 {
    if (cond != 0) { return va; }
    return vb;
}

fn get_flag(cond: i32) -> i32 {
    return pick(cond, 16, 1, 255, 2);
}

fn get_flag_anon_enum(cond: i32) -> i32 {
    return pick(cond, 16, 1, 26, 0);
}

fn foo(c: i32) -> i32 {
    return pick(c, 1002, 4, 0, 3);
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (get_flag(1) != 16) { bad += 1; }
    if (get_flag(0) != 255) { bad += 1; }
    if (get_flag_anon_enum(1) != 16) { bad += 1; }
    if (get_flag_anon_enum(0) != 26) { bad += 1; }
    if (foo(1) != 1002) { bad += 1; }
    if (foo(0) != 0) { bad += 1; }
    if (cond_warns(1, 2) != 1) { bad += 1; }
    if (cond_warns(1, 0) != 0) { bad += 1; }
    if (cond_warns(4, 3) != 0) { bad += 1; }
    return bad;
}
