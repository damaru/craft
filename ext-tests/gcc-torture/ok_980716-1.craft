// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980716-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg/va_end are concretized: stub takes the
// c-note: four pointer arguments explicitly and each of the two passes
// c-note: selects them by an index counter (match dispatch) until the
// c-note: null terminator, as va_start restarted the argument list;
// c-note: string literals become c_char arrays.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn stub(num: i32, a0: ptr c_char, a1: ptr c_char, a2: ptr c_char, a3: ptr c_char) -> void {
    var i: i32 = 0;
    while (i < 2) {
        var idx: i32 = 0;
        while (true) {
            var vp: ptr c_char = null;
            match (idx) {
                0 => { vp = a0; }
                1 => { vp = a1; }
                2 => { vp = a2; }
                default => { vp = a3; }
            }
            if (vp == null) {
                break;
            }
            idx += 1;
        }
        i += 1;
    }
}
fn main() -> i32 {
    var s0: [3]c_char = ['a' as c_char, 'b' as c_char, 0];
    var s1: [3]c_char = ['b' as c_char, 'c' as c_char, 0];
    var s2: [3]c_char = ['c' as c_char, 'x' as c_char, 0];
    stub(1, (&s0[0]) as ptr c_char, (&s1[0]) as ptr c_char, (&s2[0]) as ptr c_char, null);
    exit(0);
    return 0;
}
