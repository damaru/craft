// std/target: the target configuration as compile-time constants (M2d d16).
// Each name is an intrinsic the compiler evaluates; see ct_target.c.

pub fn ptr_bits() -> u64;
pub fn usize_bits() -> u64;
pub fn os_linux() -> bool;
pub fn arch_x86_64() -> bool;
pub fn big_endian() -> bool;
