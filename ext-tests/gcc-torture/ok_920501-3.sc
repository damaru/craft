// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920501-3.c
// tags: portable c89 needs-libc gcc-ext
// c-note: computed goto to the sole label base becomes a while loop;
// c-note: *xp++ = ip - oip is sequenced (*xp store, xp increment) with
// c-note: the pointer difference via usize casts and *ip++ sequenced,
// c-note: all in unsafe; K&R execute parameters are normalized; var
// c-note: globals tab/ip are accessed in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var tab: [9]i32 = [0, ..];
fn execute(oip: ptr c_ushort, var ip: ptr c_ushort) -> void {
    var x: i32 = 0;
    var xp: ptr i32 = null;
    unsafe {
        xp = (&tab[0]) as ptr i32;
    }
    while (true) {
        x += 1;
        if (x == 4) {
            unsafe {
                *xp = 0;
            }
            return;
        }
        unsafe {
            var diff: i32 = (((ip as usize) - (oip as usize)) as isize) as i32;
            *xp = diff;
            xp = xp + 1;
            var cur: c_ushort = *ip;
            ip = ip + 1;
        }
    }
}
fn main() -> i32 {
    var ipb: [10]c_ushort = [0, ..];
    execute((&ipb[0]) as ptr c_ushort, (&ipb[0]) as ptr c_ushort);
    unsafe {
        if (tab[0] != 0 || tab[1] != 1 || tab[2] != 2 || tab[3] != 0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
