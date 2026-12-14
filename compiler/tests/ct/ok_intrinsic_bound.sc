// dump: consts
// A provided unit's intrinsic is bound by name: every constant of target.md
// section 3 answers through the alias, so none of them falls through to the
// 'has no implementation' branch.  The values are the host configuration
// (64-bit, linux, x86_64, little endian); `g_target_override.sc` moves them
// with `--ptr-bits`.
use t = include("../../std/target.sc");
const A: u64 = t.ptr_bits();
const B: u64 = t.usize_bits();
const C: bool = t.os_linux();
const D: bool = t.arch_x86_64();
const E: bool = t.big_endian();
