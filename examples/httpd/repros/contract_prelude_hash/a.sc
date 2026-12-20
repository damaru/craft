pub fn clamped(x: u32, hi: u32) -> u32
    ensures((r) => { return r <= hi; }) by runtime
{
    if x > hi { return hi; }
    return x;
}
