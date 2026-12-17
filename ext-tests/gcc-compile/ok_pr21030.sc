// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr21030.c
// tags: portable c89
// c-note: unit is a var parameter because the loop decrements it.
// c-note: The for increment (i++, unit--) is sequenced at the body
// c-note: tail. Conditions on int use != 0.
fn foo(var unit: i32) -> void {
    for (var i: i32 = 0; unit != 0; i += 1) {
        if (i >= 0) {
            var j: i32 = i;
            while (j != 0) {
                j -= 1;
            }
        }
        unit -= 1;
    }
}
