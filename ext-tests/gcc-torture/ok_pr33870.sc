// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr33870.c
// tags: portable c89 needs-libc gcc-ext
// c-note: typedef unsigned char u8 spells c_uchar directly and the
// c-note: static inline/noinline attributes are dropped.
// c-note: __builtin_memset(a, 0, sizeof(a)) becomes the [null, ..]
// c-note: zero initializer of the local pointer array. The for loops
// c-note: whose counter is read after the loop become while loops
// c-note: over a predeclared i so the post-loop value is preserved.
// c-note: Field access through pointers uses copied locals in unsafe.
extern "C" {
    fn abort() -> void;
}
struct PgHdr {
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
fn merge_pagelist(var pA: ptr PgHdr, var pB: ptr PgHdr) -> ptr PgHdr {
    var result: PgHdr = PgHdr { pgno: 0 as c_uint, pNextHash: null, pPrevHash: null, pNextFree: null, pPrevFree: null, pNextAll: null, inJournal: 0 as c_uchar, nRef: 0 as c_short, pDirty: null, pPrevDirty: null, notUsed: 0 as c_uint };
    var pTail: ptr PgHdr = (&result) as ptr PgHdr;
    while (pA != null && pB != null) {
        var ga: c_uint = 0 as c_uint;
        var gb: c_uint = 0 as c_uint;
        unsafe {
            ga = (*pA).pgno;
            gb = (*pB).pgno;
        }
        if (ga < gb) {
            unsafe {
                (*pTail).pDirty = pA;
                pTail = pA;
                pA = (*pA).pDirty;
            }
        } else {
            unsafe {
                (*pTail).pDirty = pB;
                pTail = pB;
                pB = (*pB).pDirty;
            }
        }
    }
    if (pA != null) {
        unsafe {
            (*pTail).pDirty = pA;
        }
    } else if (pB != null) {
        unsafe {
            (*pTail).pDirty = pB;
        }
    } else {
        unsafe {
            (*pTail).pDirty = null;
        }
    }
    return result.pDirty;
}
fn sort_pagelist(var pIn: ptr PgHdr) -> ptr PgHdr {
    var a: [25]ptr PgHdr = [null, ..];
    var p: ptr PgHdr = null;
    var i: i32 = 0;
    while (pIn != null) {
        p = pIn;
        unsafe {
            pIn = (*p).pDirty;
            (*p).pDirty = null;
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
    var a: [5]PgHdr = [PgHdr { pgno: 0 as c_uint, pNextHash: null, pPrevHash: null, pNextFree: null, pPrevFree: null, pNextAll: null, inJournal: 0 as c_uchar, nRef: 0 as c_short, pDirty: null, pPrevDirty: null, notUsed: 0 as c_uint }, ..];
    a[0 as usize].pgno = 5 as c_uint;
    a[0 as usize].pDirty = (&a[1 as usize]) as ptr PgHdr;
    a[1 as usize].pgno = 4 as c_uint;
    a[1 as usize].pDirty = (&a[2 as usize]) as ptr PgHdr;
    a[2 as usize].pgno = 1 as c_uint;
    a[2 as usize].pDirty = (&a[3 as usize]) as ptr PgHdr;
    a[3 as usize].pgno = 3 as c_uint;
    a[3 as usize].pDirty = null;
    var p: ptr PgHdr = sort_pagelist((&a[0 as usize]) as ptr PgHdr);
    var pd: ptr PgHdr = null;
    unsafe {
        pd = (*p).pDirty;
    }
    if (pd == p) {
        abort();
    }
    return 0;
}
