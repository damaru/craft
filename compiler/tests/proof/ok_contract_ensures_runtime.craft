// mode: proof
// flags: --require=tested
// q: Q91
fn bump(x: u32) -> u32
    ensures((r) => { return r >= old(x); }) by runtime
{
    return x;
}
