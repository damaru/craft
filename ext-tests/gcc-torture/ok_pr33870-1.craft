// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr33870-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: typedef unsigned char u8 spells c_uchar directly; the
// c-note: anonymous inner struct becomes the named struct PgHdrX.
// c-note: static inline/noinline attributes are dropped and volatile
// c-note: on vx is dropped. __builtin_memset(a, 0, sizeof(a)) becomes
// c-note: the [null, ..] zero initializer. The duplicated a[i] = 0
// c-note: store in the C loop is collapsed to one store. For loops
// c-note: whose counter is read afterwards become while loops over a
// c-note: predeclared i. The globals xx and vx are accessed in unsafe.
extern "C" {
    fn abort() -> void;
}
struct PgHdrX {
    pgno: c_uint,
    pNextHash: ptr PgHdr,
    pPrevHash: ptr PgHdr,
    pNextFree: ptr PgHdr,
    pPrevFree: ptr PgHdr,
    pNextAll: ptr PgHdr,
    inJournal: c_uchar,
    nRef: c_short,
    pDirty: ptr PgHdr,
    pPrevDirty: ptr PgHdr,
    notUsed: c_uint
}
struct PgHdr {
    y: i32,
    x: PgHdrX
}
var xx: ptr ptr PgHdr = null;
var vx: i32 = 0;
fn merge_pagelist(var pA: ptr PgHdr, var pB: ptr PgHdr) -> ptr PgHdr {
    var result: PgHdr = PgHdr { y: 0, x: PgHdrX { pgno: 0 as c_uint, pNextHash: null, pPrevHash: null, pNextFree: null, pPrevFree: null, pNextAll: null, inJournal: 0 as c_uchar, nRef: 0 as c_short, pDirty: null, pPrevDirty: null, notUsed: 0 as c_uint } };
    var pTail: ptr PgHdr = (&result) as ptr PgHdr;
    unsafe {
        xx = (&result.x.pDirty) as ptr ptr PgHdr;
    }
    while (pA != null && pB != null) {
        var ga: c_uint = 0 as c_uint;
        var gb: c_uint = 0 as c_uint;
        unsafe {
            ga = (*pA).x.pgno;
            gb = (*pB).x.pgno;
        }
        if (ga < gb) {
            unsafe {
                (*pTail).x.pDirty = pA;
                pTail = pA;
                pA = (*pA).x.pDirty;
            }
        } else {
            unsafe {
                (*pTail).x.pDirty = pB;
                pTail = pB;
                pB = (*pB).x.pDirty;
            }
        }
        var xx_l: ptr ptr PgHdr = null;
        unsafe {
            xx_l = xx;
            var hp: ptr PgHdr = *xx_l;
            vx = (*hp).y;
        }
    }
    if (pA != null) {
        unsafe {
            (*pTail).x.pDirty = pA;
        }
    } else if (pB != null) {
        unsafe {
            (*pTail).x.pDirty = pB;
        }
    } else {
        unsafe {
            (*pTail).x.pDirty = null;
        }
    }
    return result.x.pDirty;
}
fn sort_pagelist(var pIn: ptr PgHdr) -> ptr PgHdr {
    var a: [25]ptr PgHdr = [null, ..];
    var p: ptr PgHdr = null;
    var i: i32 = 0;
    while (pIn != null) {
        p = pIn;
        unsafe {
            pIn = (*p).x.pDirty;
            (*p).x.pDirty = null;
        }
        i = 0;
        while (i < 24) {
            var ai: ptr PgHdr = null;
            unsafe {
                ai = a[i as usize];
            }
            if (ai == null) {
                unsafe {
                    a[i as usize] = p;
                }
                break;
            } else {
                p = merge_pagelist(ai, p);
                unsafe {
                    a[i as usize] = null;
                }
            }
            i += 1;
        }
        if (i == 24) {
            var ai2: ptr PgHdr = null;
            unsafe {
                ai2 = a[i as usize];
            }
            var merged: ptr PgHdr = merge_pagelist(ai2, p);
            unsafe {
                a[i as usize] = merged;
            }
        }
    }
    var rv: ptr PgHdr = null;
    unsafe {
        rv = a[0 as usize];
    }
    p = rv;
    var j: i32 = 1;
    while (j < 25) {
        var aj: ptr PgHdr = null;
        unsafe {
            aj = a[j as usize];
        }
        p = merge_pagelist(p, aj);
        j += 1;
    }
    return p;
}
fn main() -> i32 {
    var a: [5]PgHdr = [PgHdr { y: 0, x: PgHdrX { pgno: 0 as c_uint, pNextHash: null, pPrevHash: null, pNextFree: null, pPrevFree: null, pNextAll: null, inJournal: 0 as c_uchar, nRef: 0 as c_short, pDirty: null, pPrevDirty: null, notUsed: 0 as c_uint } }, ..];
    a[0 as usize].x.pgno = 5 as c_uint;
    a[0 as usize].x.pDirty = (&a[1 as usize]) as ptr PgHdr;
    a[1 as usize].x.pgno = 4 as c_uint;
    a[1 as usize].x.pDirty = (&a[2 as usize]) as ptr PgHdr;
    a[2 as usize].x.pgno = 1 as c_uint;
    a[2 as usize].x.pDirty = (&a[3 as usize]) as ptr PgHdr;
    a[3 as usize].x.pgno = 3 as c_uint;
    a[3 as usize].x.pDirty = null;
    var p: ptr PgHdr = sort_pagelist((&a[0 as usize]) as ptr PgHdr);
    var pd: ptr PgHdr = null;
    unsafe {
        pd = (*p).x.pDirty;
    }
    if (pd == p) {
        abort();
    }
    return 0;
}
