// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38752.c
// tags: portable c89
// c-note: the anonymous mtab struct is named mtab_t. The global
// c-note: mactab initialised to &mtab.unused cannot be an
// c-note: item-level initializer, so it is set inside main in
// c-note: unsafe; all var-global accesses are inside unsafe and
// c-note: the for header is sequenced as a while with breaks.
struct mstruct_t {
    baddr: i32,
}
struct mtab_t {
    mapnum: c_uint,
    unused: mstruct_t,
}
var mtab: mtab_t = mtab_t {};
var mactab: ptr mstruct_t = null;
fn main() -> i32 {
    var i: i32 = 1;
    var addr: i32 = 0;
    unsafe { mactab = (&mtab.unused) as ptr mstruct_t; }
    while (true) {
        var mn: c_uint = 0;
        unsafe { mn = mtab.mapnum; }
        if (!((i as c_uint) <= mn)) {
            break;
        }
        var mp: ptr mstruct_t = null;
        var ba: i32 = 0;
        unsafe {
            mp = mactab;
            ba = mp[i as usize].baddr;
        }
        if (addr < ba) {
            break;
        }
        i += 1;
    }
    return 0;
}
