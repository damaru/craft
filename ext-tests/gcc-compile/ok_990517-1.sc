// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990517-1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: the dg stack-size line is dropped. __builtin_memcpy and
// c-note: __builtin_memset and the GNU statement expressions around
// c-note: the two memsets are flattened to plain calls (results
// c-note: discarded in C). sdbm_hash/sdbm__putpair prototypes become
// c-note: extern declarations. ino increments and the cur+ino[k]
// c-note: cursor arithmetic are sequenced through temps inside
// c-note: unsafe; the (hash & sbit) ? New : pag choice is an if.
use mstr = cinclude("string.h");
struct datum {
    dptr: ptr c_char,
    dsize: i32
}
extern "C" {
    fn sdbm_hash(p: ptr c_char, n: i32) -> c_long;
    fn sdbm__putpair(p: ptr c_char, key: datum, val: datum) -> void;
}
fn sdbm__splpage(pag: ptr c_char, New: ptr c_char, sbit: c_long) -> void {
    var key: datum = datum { dptr: null, dsize: 0 };
    var val: datum = datum { dptr: null, dsize: 0 };
    var n: i32 = 0;
    var off: i32 = 1024;
    var cur: [1024]c_char = [0, ..];
    var ino: ptr c_short = null;
    unsafe {
        ino = (&cur[0]) as ptr c_short;
    }
    var cdst: ptr void = null;
    unsafe {
        cdst = (&cur[0]) as ptr void;
    }
    var csrc: ptr const void = null;
    unsafe {
        csrc = pag as ptr const void;
    }
    var r1: ptr void = mstr.memcpy(cdst, csrc, 1024);
    var pdst: ptr void = null;
    unsafe {
        pdst = pag as ptr void;
    }
    var r2: ptr void = mstr.memset(pdst, 0, 1024);
    var ndst: ptr void = null;
    unsafe {
        ndst = New as ptr void;
    }
    var r3: ptr void = mstr.memset(ndst, 0, 1024);
    unsafe {
        ino = ino + 1;
    }
    var ino0: i32 = 0;
    unsafe {
        ino0 = ino[0] as i32;
    }
    n = ino0;
    while (n > 0) {
        var idx0: i32 = 0;
        var idx1: i32 = 0;
        unsafe {
            idx0 = ino[0] as i32;
            idx1 = ino[1] as i32;
        }
        var base: ptr c_char = null;
        unsafe {
            base = (&cur[0]) as ptr c_char;
        }
        unsafe {
            key.dptr = base + (idx0 as usize);
            val.dptr = base + (idx1 as usize);
        }
        key.dsize = off - idx0;
        val.dsize = idx0 - idx1;
        var h: c_long = sdbm_hash(key.dptr, key.dsize);
        var chosen: ptr c_char = pag;
        if ((h & sbit) != 0) {
            chosen = New;
        }
        sdbm__putpair(chosen, key, val);
        off = idx1;
        unsafe {
            ino = ino + 2;
        }
        n = n - 2;
    }
}
