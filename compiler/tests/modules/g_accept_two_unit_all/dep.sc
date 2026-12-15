// The imported unit of the M2g g34 acceptance fixture.  It uses all
// four M2 mechanisms together: meta.embed (a compile-time embedded file),
// a cinclude'd user header from -I (a macro constant), the std/target
// constants, and meta.static_assert.  Its exported macro `pick` is expanded
// in main.sc from the interface.
use meta = include(meta.sc);
use t = include(target.sc);
cinclude("macros.h");

const LEN: usize = meta.embed("payload.txt").len;
meta.static_assert(LEN > 0, "payload.txt is not empty");
meta.static_assert(CINC_INT == 42, "macros.h CINC_INT is 42");

when (t.ptr_bits() == 64) {
    const WORD: i32 = 64;
} else {
    const WORD: i32 = 32;
}
meta.static_assert(WORD == 64, "the host target is 64-bit");

when (CINC_INT == 42) {
    const BONUS: i32 = 8;
} else {
    const BONUS: i32 = 0;
}

pub comptime fn pick(x: i32) -> i32 {
    const b: i32 = BONUS;
    return quote { $x + $b };
}

pub fn payload_len() -> i32 {
    return LEN as i32;
}
