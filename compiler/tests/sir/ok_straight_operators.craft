// dump: sir
// q: Q24 Q104
// Unary, binary, bitwise, shift, comparison and cast rvalues.
fn ops(a: i32, b: i32) -> i32 {
    const sum: i32 = a + b;
    const diff: i32 = a - b;
    const prod: i32 = a * b;
    const quot: i32 = a / b;
    const rem: i32 = a % b;
    const shl: i32 = a << 1;
    const shr: i32 = a >> 1;
    const band: i32 = a & b;
    const bor: i32 = a | b;
    const bxor: i32 = a ^ b;
    const neg: i32 = -a;
    const inv: i32 = ~a;
    const eq: bool = a == b;
    const lt: bool = a < b;
    const wider: i64 = a as i64;
    const not_eq: bool = !eq;
    const mixed: i32 = (sum + diff) * (prod - rem);
    return mixed + quot + (shl << 1) + shr + band + bor + bxor + neg + inv
           + (wider as i32) + (if lt { 1 } else { 0 }) + (if not_eq { 1 } else { 0 });
}
