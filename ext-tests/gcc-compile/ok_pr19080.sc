// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr19080.c
// tags: portable c89
// c-note: volatile in maddr is dropped (no volatile spelling). All
// c-note: ahd/scb field, array and union accesses are sequenced
// c-note: through temps inside unsafe (the if (tags) deref stays
// c-note: conditional while each following outb stays unconditional,
// c-note: as in C). The inner block locals shadowing the outer
// c-note: src/dst/a/b in C are renamed src2/dst2/a2/b2.
union bus_space_handle_t { ioport: i32, maddr: ptr c_char }
struct scb {
    hscb: ptr c_ushort
}
struct ahd_softc {
    tags: [2]i32,
    bshs: [2]bus_space_handle_t,
    dst_mode: i32,
    src_mode: i32,
    flags: i32
}
extern "C" {
    fn outb(a: i32, b: i32) -> void;
    fn foo_inb(ahd: ptr ahd_softc) -> i32;
    fn foo_int_int(a: i32, b: i32) -> i32;
    fn ahd_inb(ahd: ptr ahd_softc) -> i32;
    fn ahd_scb_active_in_fifo() -> i32;
}
fn ahd_flush_qoutfifo(var ahd: ptr ahd_softc, var scb: ptr scb) -> void {
    var src: i32 = 0;
    var dst: i32 = 0;
    var a: ptr i32 = null;
    var b: ptr i32 = null;
    var bb: i32 = 0;
    var p: i32 = 0;
    var cond: bool = false;
    var tmpi: i32 = 0;
    var tmpj: i32 = 0;
    var dummy: c_char = 0;
    var hv: c_ushort = 0;
    a = (&src) as ptr i32;
    b = (&dst) as ptr i32;
    unsafe { *a = 1; *b = 1; }
    unsafe { cond = (*ahd).src_mode == 1; }
    if (cond) {
        var src2: i32 = 0;
        var dst2: i32 = 0;
        var a2: ptr i32 = null;
        var b2: ptr i32 = null;
        a2 = (&src2) as ptr i32;
        b2 = (&dst2) as ptr i32;
        unsafe { *a2 = 1; *b2 = 1; }
    }
    unsafe {
        tmpi = (*ahd).src_mode;
        tmpj = (*ahd).dst_mode;
    }
    foo_int_int(tmpi, tmpj);
    p = 1;
    unsafe { cond = ((*ahd).src_mode == 2) && ((*ahd).dst_mode == p); }
    if (cond) {
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
    }
    unsafe { (*ahd).src_mode = 1; }
    unsafe { (*ahd).dst_mode = 2; }
    while ((ahd_inb(ahd) & 1) != 0) {
        p = 1;
        unsafe { cond = ((*ahd).src_mode == 2) && ((*ahd).dst_mode == p); }
        if (cond) {
            unsafe { cond = (*ahd).tags[0] == 1; }
            if (cond) {
                unsafe { dummy = *((*ahd).bshs[0].maddr); }
            }
            unsafe { tmpi = (*ahd).bshs[0].ioport; }
            outb(1, tmpi);
            unsafe { cond = (*ahd).tags[0] == 1; }
            if (cond) {
                unsafe { dummy = *((*ahd).bshs[0].maddr); }
            }
            unsafe { tmpi = (*ahd).bshs[0].ioport; }
            outb(1, tmpi);
        }
        unsafe { (*ahd).src_mode = 1; }
        unsafe { (*ahd).dst_mode = 2; }
        unsafe { tmpi = ahd_scb_active_in_fifo(); }
        if (tmpi == 0) {
            continue;
        }
        p = 1;
        unsafe { cond = ((*ahd).src_mode == 2) && ((*ahd).dst_mode == p); }
        if (cond) {
            unsafe { cond = (*ahd).tags[0] == 1; }
            if (cond) {
                unsafe { dummy = *((*ahd).bshs[0].maddr); }
            }
            unsafe { tmpi = (*ahd).bshs[0].ioport; }
            outb(1, tmpi);
            unsafe { cond = (*ahd).tags[0] == 1; }
            if (cond) {
                unsafe { dummy = *((*ahd).bshs[0].maddr); }
            }
            unsafe { tmpi = (*ahd).bshs[0].ioport; }
            outb(1, tmpi);
        }
        unsafe { (*ahd).src_mode = 1; }
        unsafe { (*ahd).dst_mode = 2; }
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
        unsafe { cond = ((*ahd).flags & 1) != 0; }
        if (cond) {
            foo_inb(ahd);
        }
        unsafe { cond = ((*ahd).flags & 1) != 0; }
        if (cond) {
            foo_inb(ahd);
        }
        unsafe { cond = ((*ahd).flags & 1) != 0; }
        if (cond) {
            foo_inb(ahd);
        }
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
        unsafe { cond = ((*ahd).flags & 1) != 0; }
        if (cond) {
            foo_inb(ahd);
        }
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
        unsafe {
            hv = *(*scb).hscb;
            bb = hv as i32;
        }
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
        unsafe {
            hv = *(*scb).hscb;
            bb = hv as i32;
        }
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
    }
    unsafe { cond = (*ahd).tags[0] == 1; }
    if (cond) {
        unsafe { dummy = *((*ahd).bshs[0].maddr); }
    }
    unsafe { tmpi = (*ahd).bshs[0].ioport; }
    outb(1, tmpi);
    unsafe { cond = (*ahd).tags[0] == 1; }
    if (cond) {
        unsafe { dummy = *((*ahd).bshs[0].maddr); }
    }
    unsafe { tmpi = (*ahd).bshs[0].ioport; }
    outb(1, tmpi);
    p = 1;
    unsafe { cond = ((*ahd).src_mode == 2) && ((*ahd).dst_mode == p); }
    if (cond) {
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
    }
    unsafe { (*ahd).src_mode = 1; }
    unsafe { (*ahd).dst_mode = 2; }
    unsafe { cond = ((*ahd).src_mode == 2) && ((*ahd).dst_mode == dst); }
    if (cond) {
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
        unsafe { cond = (*ahd).tags[0] == 1; }
        if (cond) {
            unsafe { dummy = *((*ahd).bshs[0].maddr); }
        }
        unsafe { tmpi = (*ahd).bshs[0].ioport; }
        outb(1, tmpi);
    }
    unsafe { (*ahd).src_mode = 1; }
    unsafe { (*ahd).dst_mode = 2; }
    unsafe {
        (*ahd).flags = (*ahd).flags | 1;
    }
}
