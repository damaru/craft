// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr30338.c
// tags: portable c89
// c-note: (int)grub_scratch_mem pointer-to-int casts and the
// c-note: integer-to-pointer dereferences are inside unsafe; the
// c-note: sums are built as i32 then cast through usize. The
// c-note: early return 0 stays inside the unsafe block.
var grub_scratch_mem: ptr c_char = null;
fn testload_func(arg: ptr c_char, flags: i32) -> i32 {
    var i: i32 = 0;
    while (i < 0x10ac0) {
        unsafe {
            var base: i32 = (grub_scratch_mem as usize) as i32;
            var a: ptr c_uchar = ((0x200000 + i + base) as usize) as ptr c_uchar;
            var b: ptr c_uchar = ((0x300000 + i + base) as usize) as ptr c_uchar;
            if ((*a) != (*b)) {
                return 0;
            }
        }
        i += 1;
    }
    return 1;
}
