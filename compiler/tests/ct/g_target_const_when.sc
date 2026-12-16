// q: Q110 Q158
// dump: consts
// `std/target`'s intrinsic constants drive `when` on OS and ARCH, a `const`
// initialiser and an array length.  The host is Linux/x86_64/64-bit.
use t = include("../../std/target.sc");

when (t.OS == t.Os.Linux) {
    const OS_NAME: i32 = 1;
} else when (t.OS == t.Os.Macos) {
    const OS_NAME: i32 = 2;
} else {
    const OS_NAME: i32 = 3;
}
when (t.ARCH == t.Arch.X86_64) {
    const ARCH_NAME: i32 = 1;
} else when (t.ARCH == t.Arch.Aarch64) {
    const ARCH_NAME: i32 = 2;
} else {
    const ARCH_NAME: i32 = 3;
}
const BITS: u32 = t.PTR_BITS;
const WORDS: u32 = t.USIZE_BITS;
const HALF: [t.USIZE_BITS / 4]u8 = [1, 2, 3, 4, 5, 6, 7, 8,
                                    9, 10, 11, 12, 13, 14, 15, 16];
fn main() -> i32 { return OS_NAME + ARCH_NAME + BITS as i32 + WORDS as i32; }
