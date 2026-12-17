// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070129.c
// tags: portable c89 gcc-ext
// c-note: the RExC_state_t typedef becomes the struct name; the
// c-note: forward declaration of regatom is dropped (definitions
// c-note: follow and calls resolve). In regatom, goto tryagain
// c-note: becomes looping back to the top of the while, the
// c-note: switch becomes if/else on the widened char code, and
// c-note: the unused defchar label is dropped. Uninitialized
// c-note: locals (ender, numlen, foldlen) are zero-initialized.
// c-note: Loop counters are manual while loops.
struct RExC_state_t {
    end: ptr c_char,
    parse: ptr c_char
}
struct regnode_string {
    str_len: c_uchar,
    string: [1]c_char
}
extern "C" {
    fn regcurly(p: ptr c_char) -> i32;
    fn reguni(st: ptr RExC_state_t, ender: c_uint, s: ptr c_uchar, unilen: ptr c_ulong) -> void;
}
fn regpiece(st: ptr RExC_state_t, flagp: ptr i32) -> ptr void {
    return regatom(null, null);
}
fn regbranch(st: ptr RExC_state_t, flagp: ptr i32, first: i32) -> ptr void {
    return regpiece(null, null);
}
fn reg(st: ptr RExC_state_t, paren: i32, flagp: ptr i32) -> ptr void {
    return regbranch(null, null, 1);
}
fn Perl_pregcomp(exp: ptr c_char, xend: ptr c_char, pm: ptr void) -> ptr void {
    var np: ptr RExC_state_t = null;
    var nf: ptr i32 = null;
    return reg(np, 0, nf);
}
fn regatom(st: ptr RExC_state_t, flagp: ptr i32) -> ptr void {
    var ret: ptr void = null;
    var flags: i32 = 0;
    while (true) {
        var again: bool = false;
        unsafe {
            var ch: i32 = (*st).parse[0 as usize] as i32;
            if (ch == 40) {
                ret = reg(st, 1, (&flags) as ptr i32);
                if ((flags & 8) != 0) {
                    again = true;
                }
            } else {
                var ender: c_uint = 0;
                var p: ptr c_char = null;
                var s: ptr c_char = null;
                var oldp: ptr c_char = null;
                var numlen: c_ulong = 0;
                var foldlen: c_ulong = 0;
                var tmpbuf: [7]c_uchar = [0, ..];
                var rstr: ptr regnode_string = ret as ptr regnode_string;
                s = (&(*rstr).string[0 as usize]) as ptr c_char;
                p = (*st).parse - 1;
                var len: c_ulong = 0;
                while (true) {
                    var len_ok: bool = (len < 127) && (p < (*st).end);
                    if (!len_ok) {
                        break;
                    }
                    var pch: i32 = p[0 as usize] as i32;
                    var special: bool = (pch == 42) || (pch == 43) || (pch == 63) || ((pch == 123) && (regcurly(p) != 0));
                    if (special) {
                        var foldbuf: ptr c_uchar = (&tmpbuf[0 as usize]) as ptr c_uchar;
                        while (foldlen != 0) {
                            var unilen1: c_ulong = 0;
                            var sc: ptr c_uchar = s as ptr c_uchar;
                            reguni(st, ender, sc, (&unilen1) as ptr c_ulong);
                            s = s + (unilen1 as usize);
                            foldlen = foldlen - numlen;
                        }
                        break;
                    }
                    var unilen2: c_ulong = 0;
                    var sc2: ptr c_uchar = s as ptr c_uchar;
                    reguni(st, ender, sc2, (&unilen2) as ptr c_ulong);
                    s = s + (unilen2 as usize);
                    len += 1;
                }
            }
        }
        if (!again) {
            break;
        }
    }
    return ret;
}
