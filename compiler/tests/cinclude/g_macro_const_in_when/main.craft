// q: Q65 Q67
// flags: -I tests/cinclude/inc -I compiler/tests/cinclude/inc
// Q67: the object-like C macro CINC_INT is translated to a typed const with
// the target's value (42), so a `when` on it takes the first branch.
cinclude("macros.h");

when (CINC_INT == 42) {
    const PICK: i32 = 1;
} else {
    const PICK: i32 = 0;
}

fn f() -> i32 {
    return PICK;
}
