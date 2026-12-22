// mode: run
// exit: 10
// q: Q109
// Call arguments with leading parenthesised expressions followed by &, ^, or |
// and bare literal operands with ^ / | must parse as value expressions, not types.
fn f(x: c_ulonglong, y: i32) -> i32 { return (x as i32) + y; }
fn chk(a: i32, b: i32) -> i32 { return a + b; }

fn main() -> i32 {
    var i: c_ulonglong = 1;
    var vma: c_ulonglong = 2;
    var mask: c_ulonglong = 0xff;
    var a: i32 = 1;
    var b: i32 = 2;
    var r1: i32 = f(((i + vma) >> (32 as c_ulonglong)) & mask, 0);
    var r2: i32 = chk(0, 0 ^ 0);
    var r3: i32 = chk(1, 0 | 1);
    var r4: i32 = chk(0, (a) & b);
    var r5: i32 = chk(0, (a) ^ b);
    var r6: i32 = chk(0, (a) | b);
    var r7: i32 = chk(0, (0) ^ 0);
    var r8: i32 = chk(1, (0) | 1);
    return r1 + r2 + r3 + r4 + r5 + r6 + r7 + r8;
}
