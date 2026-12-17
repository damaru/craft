// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr35800.c
// tags: portable c89 needs-libc
// c-note: switch becomes match with no fall-through: case 2 falls
// c-note: through to case 3, so 2 and 3 both give "short", and
// c-note: cases 4..34 fall through to case 34, so they all give
// c-note: "integer*8" (whose first byte is 'i'). name is a SafeC str
// c-note: and name[0] is its first byte as u8, converted to i32.
extern "C" {
    fn abort() -> void;
}
fn stab_xcoff_builtin_type(typenum: i32) -> i32 {
    if (typenum >= 0 || typenum < -34) {
        return 0;
    }
    var name_s: str = "";
    match (-typenum) {
        1 => { name_s = "int"; }
        2 => { name_s = "short"; }
        3 => { name_s = "short"; }
        4 ..= 34 => { name_s = "integer*8"; }
        default => { name_s = ""; }
    }
    return name_s[0 as usize] as i32;
}
fn main() -> i32 {
    if (stab_xcoff_builtin_type(0) != 0) {
        abort();
    }
    if (stab_xcoff_builtin_type(-1) != ('i' as i32)) {
        abort();
    }
    if (stab_xcoff_builtin_type(-2) != ('s' as i32)) {
        abort();
    }
    if (stab_xcoff_builtin_type(-3) != ('s' as i32)) {
        abort();
    }
    for (var i: i32 = -4; i >= -34; i -= 1) {
        if (stab_xcoff_builtin_type(i) != ('i' as i32)) {
            abort();
        }
    }
    if (stab_xcoff_builtin_type(-35) != 0) {
        abort();
    }
    return 0;
}
