// mode: run
// q: Q66 Q69 Q83
// An integer literal of usize/isize or a c_* type is checked against the
// target type's actual range (Q69/Q66), not only its C99 minimum; on a
// 64-bit target usize holds 65536 and c_int holds its 32-bit range.
const A: usize = 65536;
const B: c_int = 2147483647;
const C: c_int = -2147483648;

fn main() -> i32 {
    if A != 65536 { return 1; }
    if B != 2147483647 { return 2; }
    if C != -2147483648 { return 3; }
    return 0;
}
