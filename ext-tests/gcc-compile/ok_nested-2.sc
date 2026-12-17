// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/nested-2.c
// tags: portable c89 gcc-ext
// c-note: the GNU nested validate is lifted to item level taking
// c-note: its captures a and tagname as explicit pointer
// c-note: parameters (SafeC has no nested functions). The pointer
// c-note: comparison and tagname + 4 are inside unsafe.
fn validate_lifted(a: ptr c_char, base: ptr c_char) -> i32 {
    unsafe {
        if (a == base + (4 as usize)) {
            return 1;
        }
    }
    return 0;
}
fn CheckFile() -> void {
    var tagname: [10]c_char = [0, ..];
    var base: ptr c_char = (&tagname[0]) as ptr c_char;
    var a: ptr c_char = base;
    var same: bool = false;
    unsafe {
        same = a == base;
    }
    if (same) {
        var r: i32 = validate_lifted(a, base);
    }
}
