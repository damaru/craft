// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070501-1.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((__mode__(__HI__))) typedefs become
// c-note: aliases to c_short/c_ushort; HI/UHI alias those.
type signed16 = c_short;
type unsigned16 = c_ushort;
type HI = signed16;
type UHI = unsigned16;
fn f(y: i32) -> c_ushort {
    var tmp_b4: HI = y as c_short;
    var opval: UHI = 0 as c_ushort;
    if ((tmp_b4 as i32) == -32768) {
        opval = 32767 as c_ushort;
    } else {
        opval = ((0 - (tmp_b4 as i32))) as c_ushort;
    }
    return opval;
}
