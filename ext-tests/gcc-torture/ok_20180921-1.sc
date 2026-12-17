// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20180921-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noipa)) dropped; dummy is variadic in C, here it
// c-note: takes only the first const char* argument (extra varargs at
// c-note: the call sites are dropped, they have no effect); struct a is
// c-note: renamed A and its 9-bit field c is a plain i32 (all values
// c-note: stored fit in 9 signed bits); the unused local arrays ba, b,
// c-note: bn, d, bm and the struct a array a[] are dropped (no side
// c-note: effects; the a[] in ay = az.c && a decays to a non-null
// c-note: pointer, kept as true); locals jumped over by goto are
// c-note: hoisted to the top of aw; goto av/bi/bb stay inside one unsafe
// c-note: block over the var globals, with bb landing on a copy of the
// c-note: bb statements plus the epilogue after the while loop (the C
// c-note: fall-through would re-enter the sibling block); the goto bi
// c-note: under if (bd.c) is dropped because bd.c is 0 for bd = {5};
// c-note: a[7] reads past int a[7] in C, kept via a variable index 7;
// c-note: comma expressions are sequenced; uninitialized locals are
// c-note: zero-initialized.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct A { b: c_uint, c: i32, d: i32 }
var ss: ptr const c_char = null;
var i: [6]i32 = [0, ..];
var j: i32 = 0;
var v: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
var h: i32 = 5;
var k: i32 = 0;
var l: i32 = 0;
var n: i32 = 0;
var o: i32 = 0;
var p: i32 = 0;
var q: i32 = 0;
var r: i32 = 0;
var s: i32 = 0;
var u: i32 = 0;
var w: i32 = 0;
var x: i32 = 0;
var y: i32 = 0;
var z: i32 = 0;
var aa: i32 = 0;
var ab: i32 = 0;
var ac: i32 = 0;
var ad: i32 = 0;
var ae: i32 = 0;
var af: i32 = 0;
var ag: i32 = 8;
var ah: i32 = 0;
var ai: i32 = 0;
var aj: i32 = 0;
var ak: i32 = 0;
var al: i32 = 0;
var c: c_char = 0;
var g: A = A { b: 9, c: 5, d: 0 };
var m: [1]c_short = [0];
var t: c_short = 95;
var am: c_short = 0;
var an: i32 = 0;
var ao: i32 = 0;
var ap: i32 = 0;
fn dummy(s1: ptr const c_char) -> i32 {
    unsafe {
        ss = s1;
    }
    return 0;
}
fn aq(ar: i32) -> void {
    unsafe {
        j = ((j & 5) ^ i[((j ^ v) & 5)]);
        j = ((j & 5) ^ i[((j ^ v) & 5)]);
        j = ((j & 4095) ^ ((j ^ v) & 5));
    }
}
fn as1(ar: i32) -> void {
    unsafe {
        if (n != 0) {
            s = 0;
        }
    }
}
fn at() -> c_uint {
    unsafe {
        var au: [2]i32 = [2080555007, 0];
        var estr: [1]c_char = [0];
        for (; al != 0; al -= 1) {
            if (r != 0) {
                x -= 1;
            }
            if (g.d != 0) {
                l += 1;
            }
            dummy((&estr[0]) as ptr const c_char);
            if (u != 0) {
                var tv: i32 = au[al];
                ae = tv;
                n = tv;
            }
        }
        r = 0;
        return 0;
    }
}
fn aw(ar: i32) -> i32 {
    unsafe {
        var ax: [5]i32 = [9, 5, 5, 9, 5];
        var ay: i32 = 3;
        var az: A = A { b: 1, c: 3, d: 0 };
        var bc: A = A { b: 0, c: 0, d: 0 };
        var bd: A = A { b: 5, c: 0, d: 0 };
        var be: A = A { b: 0, c: 0, d: 0 };
        var bf: A = A { b: 908, c: 5, d: 3 };
        var a1: [7]i32 = [8, 2, 8, 2, 8, 2, 8];
        var bg: [3]i32 = [0, 0, 0];
        var bh: i32 = 0;
        var bj: i32 = 0;
        var bk: i32 = 0;
        var bl: i32 = 0;
        var estr: [1]c_char = [0];
        var sstr: [2]c_char = [' ' as c_char, 0];
        var idx7: i32 = 7;
    av:
        at();
        as1(ax[2]);
        an = ax[4];
        if (z != 0) {
            while (e != 0) {
                while (q != 0) {
                    return ax[e];
                }
                e += 1;
            }
            var condbb: bool = bc.c < g.d;
            if ((condbb as i32) <= a1[idx7]) {
                aa -= 1;
            }
        }
        var tmod: i32 = r % g.c;
        c = ((h | (tmod ^ x)) as c_char);
        dummy((&estr[0]) as ptr const c_char);
        am = (((am as i32) - ((t as i32) | x)) as c_short);
        if (h != 0) {
            while (true) {
                if (a1[o] != 0) {
                    if (ar != 0) {
                        bf = A { b: 908, c: 5, d: 3 };
                        bh = k;
                        bj = ag | ae;
                        bk = aj + 3;
                        bl = u << e;
                        if (f != 0) {
                            if (ac != 0) {
                                ak = w;
                            }
                        }
                        ag = -((ag & (t as i32)));
                        af = ag ^ af;
                        if (8 < af) {
                            break;
                        }
                        if (bj != 0) {
                            goto bi;
                        }
                        if (s != 0) {
                            dummy((&estr[0]) as ptr const c_char);
                        }
                        be.d = k;
                        w = f - bh;
                        dummy((&estr[0]) as ptr const c_char);
                        if (w != 0) {
                            goto bb;
                        }
                        ao = (((r - aa) != 0) && ((g.b) != (0 as c_uint))) as i32;
                        if (y != 0) {
                            k += 1;
                        }
                        goto av;
                    bi:
                        if (aa != 0) {
                            continue;
                        }
                        if (f != 0) {
                            if (k != 0) {
                                dummy((&estr[0]) as ptr const c_char);
                            }
                        }
                        aj = ((ac + k) ^ g.c);
                        g.c = bk;
                        ah = 0;
                        for (; ah < 3; ah += 1) {
                            if (s != 0) {
                                bg[ah] = 8;
                            }
                        }
                        if (ay == 0) {
                            dummy((&estr[0]) as ptr const c_char);
                        }
                        u = bl;
                        g = bf;
                    } else {
                        while (true) {
                            o = o + a1[ap];
                        }
                    }
                    for (; p != 0; p += 1) {
                        c = ad as c_char;
                    }
                    ad = l;
                    if (bd.c != 0) {
                        dummy((&sstr[0]) as ptr const c_char);
                    }
                }
                if (f != 0) {
                    var midx: i32 = (am as i32) + e;
                    aq(m[midx] as i32);
                    dummy((&estr[0]) as ptr const c_char);
                    dummy((&estr[0]) as ptr const c_char);
                    ab -= 1;
                }
                if (ax[4] != 0) {
                    if (l != 0) {
                        goto av;
                    }
                    f += 1;
                } else {
                    ay = (((az.c) != 0) && true) as i32;
                }
                for (; ac != 0; ac += 1) {
                    m[f] = 0;
                }
            }
        }
        h = 9;
        while (y != 0) {
            if (f != 0) {
                goto av;
            }
            y = 1;
        }
        return 0;
    bb:
        while (e != 0) {
            while (q != 0) {
                return ax[e];
            }
            e += 1;
        }
        var condbb2: bool = bc.c < g.d;
        if ((condbb2 as i32) <= a1[idx7]) {
            aa -= 1;
        }
        h = 9;
        while (y != 0) {
            if (f != 0) {
                goto av;
            }
            y = 1;
        }
        return 0;
    }
}
fn main() -> i32 {
    aw(1);
    unsafe {
        if (g.c != 5) {
            abort();
        }
    }
    return 0;
}
