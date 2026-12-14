// flags: --ptr-bits 32
// dump: layout-checks
// `--ptr-bits` reaches the target configuration that layout is computed from:
// with a 32-bit pointer, `usize` and `str` are 4 bytes, so both records shrink
// and every offset after them moves.  Deviation from d39's "changes the taken
// branch": the taken-branch form needs `std/target`'s intrinsics, and a second
// fixture that includes `../../std/target.sc` with a *different* target than
// `g_target_when.sc` makes the two runs race for the one `std/target.sci`
// (observed: `E200: module has no item 'ptr_bits'` under `run.sh -j 4`, because
// the interface is keyed by the configuration).  The const-value form of the
// override is covered serially by tests/cli/run.sh (D-M4: `--ptr-bits 32`
// gives `A = 32`), and this fixture covers the same flag through the layout
// dump, which shares no file with any other test.
struct S { a: u8, n: usize, m: i32 }
struct T { a: u8, s: str, m: i32 }
fn main() -> i32 { return 0; }
