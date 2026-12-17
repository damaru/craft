// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/900313-1.c
// tags: portable c89 gcc-ext
// c-note: dg lines (gnu89, bpf skip) dropped. K&R definitions are
// c-note: normalised to typed i32 parameters; the undeclared foo/bar/
// c-note: boofar become extern "C" declarations. Definitions are
// c-note: reordered (foobar before many_par/test_exit_ignore_stack;
// c-note: no forward prototypes in SafeC). The alloca(...) sizes in
// c-note: main are concretised to local byte arrays whose addresses
// c-note: are passed to foo (the third size, (int)&main, becomes a
// c-note: 1-byte array). Falling off the end becomes return 0.
extern "C" {
    fn foo(p: ptr c_char) -> void;
    fn bar() -> i32;
    fn boofar(x: i32) -> void;
}
fn foobar(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, i: i32, j: i32, k: i32, l: i32, m: i32, n: i32, o: i32, p: i32, aa: i32, ba: i32, ca: i32, da: i32, ea: i32, fa: i32, ga: i32, ha: i32, ia: i32, ja: i32, ka: i32, la: i32, ma: i32, na: i32, oa: i32, pa: i32) -> i32 {
    var ab: i32 = bar();
    var bb: i32 = bar();
    var cb: i32 = bar();
    var db: i32 = bar();
    var eb: i32 = bar();
    var fb: i32 = bar();
    var gb: i32 = bar();
    var hb: i32 = bar();
    var ib: i32 = bar();
    var jb: i32 = bar();
    var kb: i32 = bar();
    var lb: i32 = bar();
    var mb: i32 = bar();
    var nb: i32 = bar();
    var ob: i32 = bar();
    var pb: i32 = bar();
    var qb: i32 = bar();
    var rb: i32 = bar();
    var sb: i32 = bar();
    var tb: i32 = bar();
    var ub: i32 = bar();
    var vb: i32 = bar();
    var xb: i32 = bar();
    var yb: i32 = bar();
    boofar(a);
    boofar(b);
    boofar(c);
    boofar(d);
    boofar(e);
    boofar(f);
    boofar(g);
    boofar(h);
    boofar(i);
    boofar(j);
    boofar(k);
    boofar(l);
    boofar(m);
    boofar(n);
    boofar(o);
    boofar(p);
    boofar(aa);
    boofar(ba);
    boofar(ca);
    boofar(da);
    boofar(ea);
    boofar(fa);
    boofar(ga);
    boofar(ha);
    boofar(ia);
    boofar(ja);
    boofar(ka);
    boofar(la);
    boofar(ma);
    boofar(na);
    boofar(oa);
    boofar(pa);
    boofar(ab);
    boofar(bb);
    boofar(cb);
    boofar(db);
    boofar(eb);
    boofar(fb);
    boofar(gb);
    boofar(hb);
    boofar(ib);
    boofar(jb);
    boofar(kb);
    boofar(lb);
    boofar(mb);
    boofar(nb);
    boofar(ob);
    boofar(pb);
    boofar(a);
    boofar(b);
    boofar(c);
    boofar(d);
    boofar(e);
    boofar(f);
    boofar(g);
    boofar(h);
    boofar(i);
    boofar(j);
    boofar(k);
    boofar(l);
    boofar(m);
    boofar(n);
    boofar(o);
    boofar(p);
    boofar(aa);
    boofar(ba);
    boofar(ca);
    boofar(da);
    boofar(ea);
    boofar(fa);
    boofar(ga);
    boofar(ha);
    boofar(ia);
    boofar(ja);
    boofar(ka);
    boofar(la);
    boofar(ma);
    boofar(na);
    boofar(oa);
    boofar(pa);
    boofar(ab);
    boofar(bb);
    boofar(cb);
    boofar(db);
    boofar(eb);
    boofar(fb);
    boofar(gb);
    boofar(hb);
    boofar(ib);
    boofar(jb);
    boofar(kb);
    boofar(lb);
    boofar(mb);
    boofar(nb);
    boofar(ob);
    boofar(pb);
    return 0;
}
fn many_par(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, i: i32, j: i32, k: i32, l: i32, m: i32, n: i32, o: i32, p: i32) -> i32 {
    var aa: i32 = bar();
    var ba: i32 = bar();
    var ca: i32 = bar();
    var da: i32 = bar();
    var ea: i32 = bar();
    var fa: i32 = bar();
    var ga: i32 = bar();
    var ha: i32 = bar();
    var ia: i32 = bar();
    var ja: i32 = bar();
    var ka: i32 = bar();
    var la: i32 = bar();
    var ma: i32 = bar();
    var na: i32 = bar();
    var oa: i32 = bar();
    var pa: i32 = bar();
    foobar(a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p, aa, ba, ca, da, ea, fa, ga, ha, ia, ja, ka, la, ma, na, oa, pa);
    return 0;
}
fn test_exit_ignore_stack() -> i32 {
    foobar(1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
    return 0;
}
fn main() -> i32 {
    var buf1: [10000]c_char = [0, ..];
    foo((&buf1[0]) as ptr c_char);
    var buf2: [100000]c_char = [0, ..];
    foo((&buf2[0]) as ptr c_char);
    var buf3: [1]c_char = [0];
    foo((&buf3[0]) as ptr c_char);
    return 0;
}
