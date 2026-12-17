// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr31797.c
// tags: portable c89
// c-note: volatile on txd is dropped. ~(1U << 31) is sequenced
// c-note: into a mask local (computed in c_uint). &sc->txq_desc[]
// c-note: forms and the field reads/writes are inside unsafe; the
// c-note: loop condition re-reads txq_nactive each iteration.
struct GTeth_desc {
    ed_cmdsts: c_uint
}
struct GTeth_softc {
    txq_desc: [32]GTeth_desc,
    txq_fi: c_uint,
    txq_nactive: c_uint
}
fn GTeth_txq_free(sc: ptr GTeth_softc) -> void {
    var txd: ptr GTeth_desc = null;
    unsafe {
        txd = (&((*sc).txq_desc[0])) as ptr GTeth_desc;
        var m: c_uint = (1 as c_uint) << (31 as c_uint);
        (*txd).ed_cmdsts = (*txd).ed_cmdsts & ~m;
    }
}
fn GTeth_txq_done(sc: ptr GTeth_softc) -> void {
    while (true) {
        var na: c_uint = 0;
        unsafe {
            na = (*sc).txq_nactive;
        }
        if (!(na > (0 as c_uint))) {
            break;
        }
        var txd: ptr GTeth_desc = null;
        var cmd: c_uint = 0;
        unsafe {
            var fi: c_uint = (*sc).txq_fi;
            txd = (&((*sc).txq_desc[fi as usize])) as ptr GTeth_desc;
            cmd = (*txd).ed_cmdsts;
        }
        if (cmd != (0 as c_uint)) {
            var na1: c_uint = 0;
            unsafe {
                na1 = (*sc).txq_nactive;
            }
            if (na1 == (1 as c_uint)) {
                return;
            }
        }
        GTeth_txq_free(sc);
    }
}
