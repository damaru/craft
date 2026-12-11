// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/gcc_diag-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat -Wno-format-diag; exercises the
// c-note: __gcc_diag__/__gcc_tdiag__/__gcc_cdiag__/__gcc_cxxdiag__/
// c-note: __gcc_dump_printf__ formats (valid specifiers, %m, quote
// c-note: directives, %Z, and the warned-about bogus forms).
// c-note: SafeC has no GCC attributes and no format checking, so
// c-note: the five diag functions become bodiless variadic extern
// c-note: "C" fns and every call is kept, the warned-about forms
// c-note: type-checking as written. #include "format.h" is resolved
// c-note: by hand: wint_t is c_uint, wchar_t is c_int (the 32-bit
// c-note: wide spellings), llong/ullong are c_longlong/c_ulonglong,
// c-note: ssize_t is isize, unsigned_ptrdiff_t is usize,
// c-note: ptrdiff_t is isize, long double becomes f64, location_t
// c-note: is the named struct below, tree is ptr tree_node (the
// c-note: forward-declared union), signed/unsigned char pointers
// c-note: are ptr c_schar/ptr c_uchar. t4[5] becomes *q5 with q5 =
// c-note: t4 + 5 (ptr indexing is E505), diag(NULL) becomes
// c-note: null as ptr const c_char, diag("%s", (char*)0) becomes
// c-note: 0 as ptr c_char, the wide literal L"foo" has no SafeC wide
// c-note: string so it is bound in wfoo and passed as
// c-note: raw_ptr(wfoo) as ptr const c_char, embedded-NUL formats
// c-note: stay str literals ("\0" etc. are accepted escapes), and
// c-note: "" arguments become raw_ptr(estr). main is added
// c-note: (compile-only C file, no main).
extern "C" {
    fn diag(fmt: ptr const c_char, ...) -> c_int;
    fn tdiag(fmt: ptr const c_char, ...) -> c_int;
    fn cdiag(fmt: ptr const c_char, ...) -> c_int;
    fn cxxdiag(fmt: ptr const c_char, ...) -> c_int;
    fn dump(fmt: ptr const c_char, ...) -> c_int;
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
type __gcc_host_wide_int__ = c_longlong;
type llong = c_longlong;
type ullong = c_ulonglong;
type tree = ptr tree_node;
struct location_s {
    file: ptr const c_char,
    line: i32,
}
union tree_node {
    x: i32,
}
fn foo(i: i32, i1: i32, i2: i32, u: c_uint, d: f64, s: ptr c_char, p: ptr void, n: ptr i32, hn: ptr c_short, l: c_long, ul: c_ulong, ln: ptr c_long, ld: f64, lc: c_uint, ls: ptr c_int, ll: c_longlong, ull: c_ulonglong, un: ptr c_uint, cn: ptr const i32, ss: ptr c_schar, us: ptr c_uchar, css: ptr const c_schar, u1: c_uint, u2: c_uint, loc: ptr location_s, t1: ptr tree_node, t2: ptr tree_node, t3: ptr ptr tree_node, t4: ptr tree_node, v: ptr i32, v_len: c_uint, sz: usize, pd: isize, ssz: isize, upd: usize) -> void {
    var wfoo: str = "foo";
    var estr: str = "";
    var q5: ptr tree_node = t4 + 5;
    var r0: c_int = diag("%%");
    var r1: c_int = tdiag("%%");
    var r2: c_int = cdiag("%%");
    var r3: c_int = cxxdiag("%%");
    var r4: c_int = dump("%%");
    var r5: c_int = diag("%d%i%o%u%x%c%s%p%%", i, i, u, u, u, i, s, p);
    var r6: c_int = tdiag("%d%i%o%u%x%c%s%p%%", i, i, u, u, u, i, s, p);
    var r7: c_int = cdiag("%d%i%o%u%x%c%s%p%%", i, i, u, u, u, i, s, p);
    var r8: c_int = cxxdiag("%d%i%o%u%x%c%s%p%%", i, i, u, u, u, i, s, p);
    var r9: c_int = dump("%d%i%o%u%x%c%s%p%%", i, i, u, u, u, i, s, p);
    var r10: c_int = diag("%qd%qi%qo%qu%qx%qc%qs%qp%<%%%'%>", i, i, u, u, u, i, s, p);
    var r11: c_int = tdiag("%qd%qi%qo%qu%qx%qc%qs%qp%<%%%'%>", i, i, u, u, u, i, s, p);
    var r12: c_int = cdiag("%qd%qi%qo%qu%qx%qc%qs%qp%<%%%'%>", i, i, u, u, u, i, s, p);
    var r13: c_int = cxxdiag("%qd%qi%qo%qu%qx%qc%qs%qp%<%%%'%>", i, i, u, u, u, i, s, p);
    var r14: c_int = dump("%qd%qi%qo%qu%qx%qc%qs%qp%<%%%'%>", i, i, u, u, u, i, s, p);
    var r15: c_int = diag("%ld%li%lo%lu%lx", l, l, ul, ul, ul);
    var r16: c_int = tdiag("%ld%li%lo%lu%lx", l, l, ul, ul, ul);
    var r17: c_int = cdiag("%ld%li%lo%lu%lx", l, l, ul, ul, ul);
    var r18: c_int = cxxdiag("%ld%li%lo%lu%lx", l, l, ul, ul, ul);
    var r19: c_int = dump("%ld%li%lo%lu%lx", l, l, ul, ul, ul);
    var r20: c_int = diag("%lld%lli%llo%llu%llx", ll, ll, ull, ull, ull);
    var r21: c_int = tdiag("%lld%lli%llo%llu%llx", ll, ll, ull, ull, ull);
    var r22: c_int = cdiag("%lld%lli%llo%llu%llx", ll, ll, ull, ull, ull);
    var r23: c_int = cxxdiag("%lld%lli%llo%llu%llx", ll, ll, ull, ull, ull);
    var r24: c_int = dump("%lld%lli%llo%llu%llx", ll, ll, ull, ull, ull);
    var r25: c_int = diag("%wd%wi%wo%wu%wx", ll, ll, ull, ull, ull);
    var r26: c_int = tdiag("%wd%wi%wo%wu%wx", ll, ll, ull, ull, ull);
    var r27: c_int = cdiag("%wd%wi%wo%wu%wx", ll, ll, ull, ull, ull);
    var r28: c_int = cxxdiag("%wd%wi%wo%wu%wx", ll, ll, ull, ull, ull);
    var r29: c_int = dump("%wd%wi%wo%wu%wx", ll, ll, ull, ull, ull);
    var r30: c_int = diag("%zd%zi%zo%zu%zx", ssz, ssz, sz, sz, sz);
    var r31: c_int = tdiag("%zd%zi%zo%zu%zx", ssz, ssz, sz, sz, sz);
    var r32: c_int = cdiag("%zd%zi%zo%zu%zx", ssz, ssz, sz, sz, sz);
    var r33: c_int = cxxdiag("%zd%zi%zo%zu%zx", ssz, ssz, sz, sz, sz);
    var r34: c_int = dump("%zd%zi%zo%zu%zx", ssz, ssz, sz, sz, sz);
    var r35: c_int = diag("%td%ti%to%tu%tx", pd, pd, upd, upd, upd);
    var r36: c_int = tdiag("%td%ti%to%tu%tx", pd, pd, upd, upd, upd);
    var r37: c_int = cdiag("%td%ti%to%tu%tx", pd, pd, upd, upd, upd);
    var r38: c_int = cxxdiag("%td%ti%to%tu%tx", pd, pd, upd, upd, upd);
    var r39: c_int = dump("%td%ti%to%tu%tx", pd, pd, upd, upd, upd);
    var r40: c_int = diag("%.*s", i, s);
    var r41: c_int = tdiag("%.*s", i, s);
    var r42: c_int = cdiag("%.*s", i, s);
    var r43: c_int = cxxdiag("%.*s", i, s);
    var r44: c_int = dump("%.*s", i, s);
    var r45: c_int = diag("%m");
    var r46: c_int = tdiag("%m");
    var r47: c_int = cdiag("%m");
    var r48: c_int = cxxdiag("%m");
    var r49: c_int = dump("%m");
    var r50: c_int = tdiag("%<%D%F%T%V%>", t1, t1, t1, t1);
    var r51: c_int = tdiag("%<%+D%+F%+T%+V%>", t1, t1, t1, t1);
    var r52: c_int = tdiag("%q+D%q+F%q+T%q+V", t1, t1, t1, t1);
    var r53: c_int = tdiag("%<%D%D%D%D%>", t1, t2, *t3, *q5);
    var r54: c_int = cdiag("%<%D%F%T%V%>", t1, t1, t1, t1);
    var r55: c_int = cdiag("%<%+D%+F%+T%+V%>", t1, t1, t1, t1);
    var r56: c_int = cdiag("%q+D%q+F%q+T%q+V", t1, t1, t1, t1);
    var r57: c_int = cdiag("%<%D%D%D%D%>", t1, t2, *t3, *q5);
    var r58: c_int = cdiag("%<%E%>", t1);
    var r59: c_int = cxxdiag("%<%A%D%E%F%T%V%>", t1, t1, t1, t1, t1, t1);
    var r60: c_int = cxxdiag("%<%D%D%D%D%>", t1, t2, *t3, *q5);
    var r61: c_int = cxxdiag("%<%#A%#D%#E%#F%#T%#V%>", t1, t1, t1, t1, t1, t1);
    var r62: c_int = cxxdiag("%<%+A%+D%+E%+F%+T%+V%>", t1, t1, t1, t1, t1, t1);
    var r63: c_int = cxxdiag("%<%+#A%+#D%+#E%+#F%+#T%+#V%>", t1, t1, t1, t1, t1, t1);
    var r64: c_int = cxxdiag("%C%L%O%P%Q", i, i, i, i, i);
    var r65: c_int = tdiag("%v", i);
    var r66: c_int = cdiag("%v%qv%#v", i, i, i);
    var r67: c_int = cxxdiag("%v", i);
    var r68: c_int = tdiag("%Z", v, v_len);
    var r69: c_int = cdiag("%Z", v, v_len);
    var r70: c_int = cxxdiag("%Z", v, v_len);
    var r71: c_int = dump("%Z", v, v_len);
    var r72: c_int = diag("%m", i);
    var r73: c_int = tdiag("%m", i);
    var r74: c_int = cdiag("%m", i);
    var r75: c_int = cxxdiag("%m", i);
    var r76: c_int = dump("%m", i);
    var r77: c_int = diag("%#m");
    var r78: c_int = tdiag("%#m");
    var r79: c_int = cdiag("%#m");
    var r80: c_int = cxxdiag("%#m");
    var r81: c_int = dump("%#m");
    var r82: c_int = diag("%+m");
    var r83: c_int = tdiag("%+m");
    var r84: c_int = cdiag("%+m");
    var r85: c_int = cxxdiag("%+m");
    var r86: c_int = dump("%+m");
    var r87: c_int = diag("%D", t1);
    var r88: c_int = tdiag("%A", t1);
    var r89: c_int = tdiag("%E", t1);
    var r90: c_int = tdiag("%#D", t1);
    var r91: c_int = cdiag("%A", t1);
    var r92: c_int = cdiag("%#D", t1);
    var r93: c_int = cdiag("%<%+D%>", t1);
    var r94: c_int = cxxdiag("%C");
    var r95: c_int = cxxdiag("%C", l);
    var r96: c_int = cxxdiag("%C", i, i);
    var r97: c_int = cxxdiag("%#C", i);
    var r98: c_int = cxxdiag("%+C", i);
    var r99: c_int = tdiag("%D");
    var r100: c_int = cdiag("%D");
    var r101: c_int = cxxdiag("%D");
    var r102: c_int = tdiag("%D", i);
    var r103: c_int = cdiag("%D", i);
    var r104: c_int = cxxdiag("%D", i);
    var r105: c_int = tdiag("%D", t1, t1);
    var r106: c_int = cdiag("%D", t1, t1);
    var r107: c_int = cxxdiag("%D", t1, t1);
    var r108: c_int = tdiag("%V", i);
    var r109: c_int = cdiag("%V", i);
    var r110: c_int = cxxdiag("%V", i);
    var r111: c_int = tdiag("%v", t1);
    var r112: c_int = cdiag("%v", t1);
    var r113: c_int = cxxdiag("%v", t1);
    var r114: c_int = tdiag("%Z");
    var r115: c_int = tdiag("%Z", t1);
    var r116: c_int = diag("%X\n", u);
    var r117: c_int = diag("%f\n", d);
    var r118: c_int = diag("%e\n", d);
    var r119: c_int = diag("%E\n", d);
    var r120: c_int = diag("%g\n", d);
    var r121: c_int = diag("%G\n", d);
    var r122: c_int = diag("%n\n", n);
    var r123: c_int = diag("%hd\n", i);
    var r124: c_int = diag("%-d", i);
    var r125: c_int = tdiag("%-d", i);
    var r126: c_int = cdiag("%-d", i);
    var r127: c_int = cxxdiag("%-d", i);
    var r128: c_int = diag("% d", i);
    var r129: c_int = tdiag("% d", i);
    var r130: c_int = cdiag("% d", i);
    var r131: c_int = cxxdiag("% d", i);
    var r132: c_int = diag("%#o", u);
    var r133: c_int = tdiag("%#o", u);
    var r134: c_int = cdiag("%#o", u);
    var r135: c_int = cxxdiag("%#o", u);
    var r136: c_int = diag("%0d", i);
    var r137: c_int = tdiag("%0d", i);
    var r138: c_int = cdiag("%0d", i);
    var r139: c_int = cxxdiag("%0d", i);
    var r140: c_int = diag("%08d", i);
    var r141: c_int = tdiag("%08d", i);
    var r142: c_int = cdiag("%08d", i);
    var r143: c_int = cxxdiag("%08d", i);
    var r144: c_int = diag("%+d\n", i);
    var r145: c_int = tdiag("%+d\n", i);
    var r146: c_int = cdiag("%+d\n", i);
    var r147: c_int = cxxdiag("%+d\n", i);
    var r148: c_int = diag("%3d\n", i);
    var r149: c_int = tdiag("%3d\n", i);
    var r150: c_int = cdiag("%3d\n", i);
    var r151: c_int = cxxdiag("%3d\n", i);
    var r152: c_int = diag("%-3d\n", i);
    var r153: c_int = tdiag("%-3d\n", i);
    var r154: c_int = cdiag("%-3d\n", i);
    var r155: c_int = cxxdiag("%-3d\n", i);
    var r156: c_int = diag("%.7d\n", i);
    var r157: c_int = tdiag("%.7d\n", i);
    var r158: c_int = cdiag("%.7d\n", i);
    var r159: c_int = cxxdiag("%.7d\n", i);
    var r160: c_int = diag("%+9.4d\n", i);
    var r161: c_int = tdiag("%+9.4d\n", i);
    var r162: c_int = cdiag("%+9.4d\n", i);
    var r163: c_int = cxxdiag("%+9.4d\n", i);
    var r164: c_int = diag("%.3ld\n", l);
    var r165: c_int = tdiag("%.3ld\n", l);
    var r166: c_int = cdiag("%.3ld\n", l);
    var r167: c_int = cxxdiag("%.3ld\n", l);
    var r168: c_int = diag("%d %lu\n", i, ul);
    var r169: c_int = diag("%d", l);
    var r170: c_int = diag("%wd", l);
    var r171: c_int = diag("%d", ll);
    var r172: c_int = diag("%*s", i, s);
    var r173: c_int = diag("%*.*s", i, i, s);
    var r174: c_int = diag("%*d\n", i1, i);
    var r175: c_int = diag("%.*d\n", i2, i);
    var r176: c_int = diag("%*.*ld\n", i1, i2, l);
    var r177: c_int = diag("%ld", i);
    var r178: c_int = diag("%s", n);
    var r179: c_int = diag("%d%d", i);
    var r180: c_int = diag("%d", i, i);
    var r181: c_int = diag(raw_ptr(estr) as ptr const c_char);
    var r182: c_int = diag("\0");
    var r183: c_int = diag("%d\0", i);
    var r184: c_int = diag("%d\0%d", i, i);
    var nfmt: ptr const c_char = null;
    var r185: c_int = diag(nfmt);
    var r186: c_int = diag("%");
    var r187: c_int = diag(raw_ptr(wfoo) as ptr const c_char);
    var zp: ptr c_char = null;
    var r188: c_int = diag("%s", zp);
    var r189: c_int = printf("%d\n", ll);
    return;
}
fn main() -> i32 {
    return 0;
}
