// dump: consts
// A provided unit's intrinsic constant is bound by name: every constant of
// target.md section 3 answers through the alias, so none of them falls
// through to the 'has no implementation' branch.  The values are the host
// configuration (64-bit, linux, x86_64, little endian); the per-configuration
// fixtures move them with `--ptr-bits`, `--release` and `--freestanding`.
use t = include("../../std/target.sc");
const A: u32 = t.PTR_BITS;
const B: u32 = t.USIZE_BITS;
const C: bool = t.OS == t.Os.Linux;
const D: bool = t.ARCH == t.Arch.X86_64;
const E: bool = t.ENDIAN == t.Endian.Big;
