// mode: run
// exit: 63
// A `std/target` constant used at run time folds to its value (64-bit
// Linux x86_64 debug hosted: 1 + 2 + 4 + 8 + 16 + 32 = 63).  The emitted C
// names no `g_PTR_BITS`-style object: the module has no defining unit.
use t = include("../../std/target.sc");
fn main() -> i32 {
    var r: i32 = 0;
    when (t.OS == t.Os.Linux) { r = r + 1; } else { r = r + 10; }
    when (t.ARCH == t.Arch.X86_64) { r = r + 2; } else { r = r + 20; }
    if t.DEBUG { r = r + 4; }
    if t.HOSTED { r = r + 8; }
    if t.OS == t.Os.Linux { r = r + 16; }
    if t.PTR_BITS == 64 { r = r + 32; }
    return r;
}
