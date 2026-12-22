// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020121-1.c
// tags: portable c89
// c-note: disphist is defined before display (its pointer is used
// c-note: there). The 2/2/2/1/1-bit bit-fields become plain c_uint
// c-note: fields (widths are not preserved; only zero stores are made;
// c-note: lock is renamed lock_v).
// c-note: The chained field stores are sequenced inside unsafe.
struct disphist {
    next: ptr disphist,
    name: ptr c_char,
    startTries: i32,
    rLogin: c_uint,
    sd_how: c_uint,
    sd_when: c_uint,
    lock_v: c_uint,
    goodExit: c_uint,
    nuser: ptr c_char,
    npass: ptr c_char,
    nargs: ptr ptr c_char
}
struct display {
    hstent: ptr disphist,
    pid: i32,
    status: i32
}
fn StartDisplay(d: ptr display) -> void {
    unsafe {
        (*d).pid = 0;
        (*d).status = 0;
        var h: ptr disphist = (*d).hstent;
        (*h).lock_v = 0;
        (*h).rLogin = 0;
        (*h).goodExit = 0;
        (*h).sd_how = 0;
        (*h).sd_when = 0;
    }
}
