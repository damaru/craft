// source: refs/tinycc/tests/tests2/46_grep.c
// tags: portable c89 needs-libc needs-cpp
// run: File 46_grep.c:
// run: /* vim: set expandtab ts=4 sw=3 sts=3 tw=80 :*/
// run:
// c-note: Pointer pattern/line buffers become index arithmetic over
// c-note: the lbuf/pbuf globals (pp_get/pp_set/pb_get/pb_set/lb_get
// c-note: helpers, all accesses in unsafe); pmatch returns -1 for
// c-note: null. Class/range loop logic is sequenced form-for-form.
// c-note: documentation/patdoc string-pointer arrays become literal
// c-note: printf lines in help_doc/help_pat. stdin/stderr objects
// c-note: are not exposed by cinclude (E200): fdopen(0/2) stands in.
// c-note: file() renamed file_fn (file is a prelude name, TI-15).
// c-note: find/replace of argv entries (nulling) kept in unsafe.
use io = cinclude("stdio.h");
use st = cinclude("stdlib.h");
use ct = cinclude("ctype.h");

extern "C" {
    type FILE;
    fn fopen(path: ptr const c_char, mode: ptr const c_char) -> ptr FILE;
    fn fclose(f: ptr FILE) -> c_int;
    fn fprintf(f: ptr FILE, fmt: ptr const c_char, ...) -> c_int;
    fn fgets(s: ptr c_char, n: c_int, f: ptr FILE) -> ptr c_char;
    fn fdopen(fd: c_int, mode: ptr const c_char) -> ptr FILE;
}
var cflag_g: i32 = 0;
var fflag_g: i32 = 0;
var nflag_g: i32 = 0;
var vflag_g: i32 = 0;
var debug_g: i32 = 0;
var pp_g: i32 = 0;
var stderr_g: ptr FILE = null;
var lbuf_g: [512]c_char = [0 as c_char, ..];
var pbuf_g: [256]c_char = [0 as c_char, ..];
fn pp_get() -> i32 {
    unsafe { return pp_g; }
}
fn pp_set(v: i32) -> void {
    unsafe { pp_g = v; }
}
fn pb_get(i: i32) -> c_char {
    unsafe { return pbuf_g[i]; }
}
fn pb_set(i: i32, v: c_char) -> void {
    unsafe { pbuf_g[i] = v; }
}
fn lb_get(i: i32) -> c_char {
    unsafe { return lbuf_g[i]; }
}
fn get_stderr() -> ptr FILE {
    var f: ptr FILE = null;
    unsafe {
        if (stderr_g == null) {
            stderr_g = fdopen(2 as c_int, "w");
        }
        f = stderr_g;
    }
    return f;
}
fn file_fn(s: ptr c_char) -> void {
    io.printf("File %s:\n", s);
}
fn cant(s: ptr c_char) -> void {
    var u: c_int = fprintf(get_stderr(), "%s: cannot open\n", s);
}
fn msg_error(s: str) -> void {
    var u: c_int = fprintf(get_stderr(), "%s", s);
    st.exit(1 as c_int);
}
fn usage(s: str) -> void {
    var u1: c_int = fprintf(get_stderr(), "?GREP-E-%s\n", s);
    var u2: c_int = fprintf(get_stderr(), "Usage: grep [-cfnv] pattern [file ...].  grep ? for help\n");
    st.exit(1 as c_int);
}
fn help_doc() -> void {
    io.printf("%s\n", "grep searches a file for a given pattern.  Execute by");
    io.printf("%s\n", "   grep [flags] regular_expression file_list\n");
    io.printf("%s\n", "Flags are single characters preceded by '-':");
    io.printf("%s\n", "   -c      Only a count of matching lines is printed");
    io.printf("%s\n", "   -f      Print file name for matching lines switch, see below");
    io.printf("%s\n", "   -n      Each line is preceded by its line number");
    io.printf("%s\n", "   -v      Only print non-matching lines\n");
    io.printf("%s\n", "The file_list is a list of files (wildcards are acceptable on RSX modes).");
    io.printf("%s\n", "\nThe file name is normally printed if there is a file given.");
    io.printf("%s\n", "The -f flag reverses this action (print name no file, not if more).\n");
}
fn help_pat() -> void {
    io.printf("%s\n", "The regular_expression defines the pattern to search for.  Upper- and");
    io.printf("%s\n", "lower-case are always ignored.  Blank lines never match.  The expression");
    io.printf("%s\n", "should be quoted to prevent file-name translation.");
    io.printf("%s\n", "x      An ordinary character (not mentioned below) matches that character.");
    io.printf("%s\n", "'\\'    The backslash quotes any character.  \"\\$\" matches a dollar-sign.");
    io.printf("%s\n", "'^'    A circumflex at the beginning of an expression matches the");
    io.printf("%s\n", "       beginning of a line.");
    io.printf("%s\n", "'$'    A dollar-sign at the end of an expression matches the end of a line.");
    io.printf("%s\n", "'.'    A period matches any character except \"new-line\".");
    io.printf("%s\n", "':a'   A colon matches a class of characters described by the following");
    io.printf("%s\n", "':d'     character.  \":a\" matches any alphabetic, \":d\" matches digits,");
    io.printf("%s\n", "':n'     \":n\" matches alphanumerics, \": \" matches spaces, tabs, and");
    io.printf("%s\n", "': '     other control characters, such as new-line.");
    io.printf("%s\n", "'*'    An expression followed by an asterisk matches zero or more");
    io.printf("%s\n", "       occurrences of that expression: \"fo*\" matches \"f\", \"fo\",");
    io.printf("%s\n", "       \"foo\", etc.");
    io.printf("%s\n", "'+'    An expression followed by a plus sign matches one or more");
    io.printf("%s\n", "       occurrences of that expression: \"fo+\" matches \"fo\", etc.");
    io.printf("%s\n", "'-'    An expression followed by a minus sign optionally matches");
    io.printf("%s\n", "       the expression.");
    io.printf("%s\n", "'[]'   A string enclosed in square brackets matches any character in");
    io.printf("%s\n", "       that string, but no others.  If the first character in the");
    io.printf("%s\n", "       string is a circumflex, the expression matches any character");
    io.printf("%s\n", "       except \"new-line\" and the characters in the string.  For");
    io.printf("%s\n", "       example, \"[xyz]\" matches \"xx\" and \"zyx\", while \"[^xyz]\"");
    io.printf("%s\n", "       matches \"abc\" but not \"axb\".  A range of characters may be");
    io.printf("%s\n", "       specified by two characters separated by \"-\".  Note that,");
    io.printf("%s\n", "       [a-z] matches alphabetics, while [z-a] never matches.");
    io.printf("%s\n", "The concatenation of regular expressions is a regular expression.");
}

fn store(op: i32) -> void {
    if (pp_get() >= 256) {
        msg_error("Pattern too complex\n");
    }
    pb_set(pp_get(), op as c_char);
    pp_set(pp_get() + 1);
}
fn badpat(message: str, source: ptr c_char, stop: ptr c_char) -> void {
    var diff: usize = 0;
    var lastc: c_char = 0 as c_char;
    unsafe {
        diff = (stop as usize) - (source as usize);
        lastc = *(stop - 1);
    }
    var u1: c_int = fprintf(get_stderr(), "-GREP-E-%s, pattern is\"%s\"\n", message, source);
    var u2: c_int = fprintf(get_stderr(), "-GREP-E-Stopped at byte %ld, '%c'\n", diff as c_long, lastc as c_int);
    msg_error("?GREP-E-Bad pattern\n");
}
fn cclass(source: ptr c_char, src: ptr c_char) -> ptr c_char {
    var s: ptr c_char = src;
    var o: i32 = 5;
    var sc0: i32 = 0;
    unsafe { sc0 = (*s) as i32; }
    if (sc0 == 94) {
        unsafe { s = s + 1; }
        o = 6;
    }
    store(o);
    var cp: i32 = pp_get();
    store(0);
    var c: i32 = 0;
    while (true) {
        unsafe {
            c = (*s) as i32;
            s = s + 1;
        }
        if (c == 0 || c == 93) { break; }
        if (c == 92) {
            var c2: i32 = 0;
            unsafe {
                c2 = (*s) as i32;
                s = s + 1;
            }
            if (c2 == 0) {
                badpat("Class terminates badly", source, s);
            } else {
                store(ct.tolower(c2 as c_int) as i32);
            }
        } else if (c == 45 && (pp_get() - cp) > 1 && peek_ok(s, 93) && peek_ok(s, 0)) {
            var rc: i32 = pb_get(pp_get() - 1) as i32;
            pb_set(pp_get() - 1, 14 as c_char);
            store(rc);
            var ec: i32 = 0;
            unsafe {
                ec = (*s) as i32;
                s = s + 1;
            }
            store(ct.tolower(ec as c_int) as i32);
        } else {
            store(ct.tolower(c as c_int) as i32);
        }
    }
    if (c != 93) {
        badpat("Unterminated class", source, s);
    }
    var cnt: i32 = pp_get() - cp;
    if (cnt >= 256) {
        badpat("Class too large", source, s);
    }
    if (cnt == 0) {
        badpat("Empty class", source, s);
    }
    pb_set(cp, cnt as c_char);
    return s;
}
fn peek_ok(s: ptr c_char, code: i32) -> bool {
    var v: i32 = 0;
    unsafe { v = (*s) as i32; }
    return v != code;
}
fn compile(source: ptr c_char) -> void {
    var s: ptr c_char = source;
    var lp: i32 = 0;
    var dbg: i32 = 0;
    unsafe {
        pp_g = 0;
        lp = 0;
        dbg = debug_g;
    }
    while (true) {
        var c: i32 = 0;
        unsafe {
            c = (*s) as i32;
            s = s + 1;
        }
        if (c == 0) { break; }
        if (c == 42 || c == 43 || c == 45) {
            if (pp_get() == 0) {
                badpat("Illegal occurrence op.", source, s);
            }
            var o: i32 = pb_get(pp_get() - 1) as i32;
            if (o == 2 || o == 3 || o == 7 || o == 8 || o == 9) {
                badpat("Illegal occurrence op.", source, s);
            }
            store(15);
            store(15);
            var spp: i32 = pp_get();
            var pp2: i32 = pp_get();
            while (true) {
                pp2 -= 1;
                if (!(pp2 > lp)) { break; }
                pb_set(pp2, pb_get(pp2 - 1));
            }
            var nop: i32 = 8;
            if (c == 42) {
                nop = 7;
            } else if (c == 45) {
                nop = 9;
            }
            pb_set(pp2, nop as c_char);
            pp_set(spp);
        } else {
            lp = pp_get();
            match (c) {
                94 => { store(2); }
                36 => { store(3); }
                46 => { store(4); }
                91 => { s = cclass(source, s); }
                58 => {
                    var sc1: i32 = 0;
                    unsafe { sc1 = (*s) as i32; }
                    if (sc1 != 0) {
                        unsafe { s = s + 1; }
                        var tc: i32 = ct.tolower(sc1 as c_int) as i32;
                        match (tc) {
                            97 => { store(10); }
                            100 => { store(11); }
                            110 => { store(12); }
                            32 => { store(13); }
                            default => { badpat("Unknown : type", source, s); }
                        }
                    } else {
                        badpat("No : type", source, s);
                    }
                }
                92 => {
                    var sc2: i32 = 0;
                    unsafe { sc2 = (*s) as i32; }
                    if (sc2 != 0) {
                        unsafe {
                            c = (*s) as i32;
                            s = s + 1;
                        }
                    }
                    store(1);
                    store(ct.tolower(c as c_int) as i32);
                }
                default => {
                    store(1);
                    store(ct.tolower(c as c_int) as i32);
                }
            }
        }
    }
    store(15);
    store(0);
    if (dbg != 0) {
        var li: i32 = 0;
        while (li < pp_get()) {
            var dc: i32 = (pb_get(li) as i32) & 255;
            li += 1;
            if (dc < 32) {
                io.printf("\\%o ", dc);
            } else {
                io.printf("%c ", dc);
            }
        }
        io.printf("\n");
    }
}
fn pmatch(l0: i32, p0: i32) -> i32 {
    var l: i32 = l0;
    var p: i32 = p0;
    var dbg: i32 = 0;
    unsafe { dbg = debug_g; }
    if (dbg > 1) {
        unsafe { io.printf("pmatch(\"%s\")\n", (&lbuf_g[l0]) as ptr const c_char); }
    }
    while (true) {
        var op: i32 = pb_get(p) as i32;
        p += 1;
        if (op == 15) { break; }
        if (dbg > 1) {
            io.printf("byte[%ld] = 0%o, '%c', op = 0%o\n", (l - l0) as c_long, lb_get(l) as i32, lb_get(l) as i32, op);
        }
        match (op) {
            1 => {
                var matched: bool = ct.tolower(lb_get(l) as c_int) == (pb_get(p) as c_int);
                l += 1;
                p += 1;
                if (!matched) { return -1; }
            }
            2 => {
                if (l != 0) { return -1; }
            }
            3 => {
                if (lb_get(l) != (0 as c_char)) { return -1; }
            }
            4 => {
                var ac: c_char = lb_get(l);
                l += 1;
                if (ac == (0 as c_char)) { return -1; }
            }
            5 => {
                var dc: i32 = lb_get(l) as i32;
                l += 1;
                if (dc < 48 || dc > 57) { return -1; }
            }
            10 => {
                var dc2: i32 = ct.tolower(lb_get(l) as c_int) as i32;
                l += 1;
                if (dc2 < 97 || dc2 > 122) { return -1; }
            }
            12 => {
                var dc3: i32 = ct.tolower(lb_get(l) as c_int) as i32;
                l += 1;
                if (dc3 >= 97 && dc3 <= 122) {
                } else if (dc3 < 48 || dc3 > 57) {
                    return -1;
                }
            }
            13 => {
                var dc4: i32 = lb_get(l) as i32;
                l += 1;
                if (dc4 == 0 || dc4 > 32) { return -1; }
            }
            6 | 5 => {
                var cc: i32 = ct.tolower(lb_get(l) as c_int) as i32;
                l += 1;
                var n: i32 = (pb_get(p) as i32) & 255;
                p += 1;
                while (true) {
                    var pv: i32 = pb_get(p) as i32;
                    if (pv == 14) {
                        p += 3;
                        n -= 2;
                        if (cc >= (pb_get(p - 2) as i32) && cc <= (pb_get(p - 1) as i32)) { break; }
                    } else {
                        var pv2: i32 = pb_get(p) as i32;
                        p += 1;
                        if (cc == pv2) { break; }
                    }
                    n -= 1;
                    if (!(n > 1)) { break; }
                }
                if (((op == 5) == (n <= 1))) { return -1; }
                if (op == 5) {
                    p += n - 2;
                }
            }
            9 => {
                var e: i32 = pmatch(l, p);
                while ((pb_get(p) as i32) != 15) {
                    p += 1;
                }
                if (e != -1) {
                    l = e;
                }
            }
            8 | 7 => {
                if (op == 8) {
                    var e1: i32 = pmatch(l, p);
                    if (e1 == -1) { return -1; }
                    l = e1;
                }
                var are: i32 = l;
                while (lb_get(l) != (0 as c_char)) {
                    var e2: i32 = pmatch(l, p);
                    if (e2 == -1) { break; }
                    l = e2;
                }
                while ((pb_get(p) as i32) != 15) {
                    p += 1;
                }
                while (l > are) {
                    var e3: i32 = pmatch(l, p);
                    if (e3 != -1) { return e3; }
                    l -= 1;
                }
                var e4: i32 = pmatch(l, p);
                if (e4 != -1) { return e4; }
                return -1;
            }
            default => {
                io.printf("Bad op code %d\n", op);
                msg_error("Cannot happen -- match\n");
            }
        }
    }
    return l;
}
fn match_line() -> i32 {
    var l: i32 = 0;
    while (lb_get(l) != (0 as c_char)) {
        if (pmatch(l, 0) != -1) {
            return 1;
        }
        l += 1;
    }
    return 0;
}
fn grep_file(fp: ptr FILE, fn_name: ptr c_char) -> void {
    var lno: i32 = 0;
    var count: i32 = 0;
    var cf: i32 = 0;
    var ff: i32 = 0;
    var nf: i32 = 0;
    var vf: i32 = 0;
    unsafe {
        cf = cflag_g;
        ff = fflag_g;
        nf = nflag_g;
        vf = vflag_g;
    }
    var fnp: ptr c_char = fn_name;
    while (true) {
        var gr: ptr c_char = null;
        unsafe { gr = fgets((&lbuf_g[0]) as ptr c_char, 512 as c_int, fp); }
        if (gr == null) { break; }
        lno += 1;
        var m: i32 = match_line();
        if ((m != 0 && vf == 0) || (m == 0 && vf != 0)) {
            count += 1;
            if (cf == 0) {
                if (ff != 0 && fnp != null) {
                    file_fn(fnp);
                    fnp = null;
                }
                if (nf != 0) {
                    io.printf("%d\t", lno);
                }
                unsafe { io.printf("%s\n", (&lbuf_g[0]) as ptr const c_char); }
            }
        }
    }
    if (cf != 0) {
        if (ff != 0 && fnp != null) {
            file_fn(fnp);
        }
        io.printf("%d\n", count);
    }
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    if (argc <= 1) {
        usage("No arguments");
    }
    var a1: ptr c_char = null;
    unsafe { a1 = argv[1]; }
    var a1c0: i32 = 0;
    var a1c1: i32 = 0;
    unsafe {
        a1c0 = (*a1) as i32;
        a1c1 = (*(a1 + 1)) as i32;
    }
    if (argc == 2 && a1c0 == 63 && a1c1 == 0) {
        help_doc();
        help_pat();
        return 0;
    }
    var nfile: i32 = argc - 1;
    var gotpattern: i32 = 0;
    var i: i32 = 0;
    for (i = 1; i < argc; i += 1) {
        var p: ptr c_char = null;
        unsafe { p = argv[i]; }
        var pc0: i32 = 0;
        unsafe { pc0 = (*p) as i32; }
        if (pc0 == 45) {
            unsafe { p = p + 1; }
            while (true) {
                var c: i32 = 0;
                unsafe {
                    c = (*p) as i32;
                    p = p + 1;
                }
                if (c == 0) { break; }
                var tc: i32 = ct.tolower(c as c_int) as i32;
                match (tc) {
                    63 => { help_doc(); }
                    99 => { unsafe { cflag_g += 1; } }
                    100 => { unsafe { debug_g += 1; } }
                    102 => { unsafe { fflag_g += 1; } }
                    110 => { unsafe { nflag_g += 1; } }
                    118 => { unsafe { vflag_g += 1; } }
                    default => { usage("Unknown flag"); }
                }
            }
            unsafe { argv[i] = null; }
            nfile -= 1;
        } else if (gotpattern == 0) {
            compile(p);
            unsafe { argv[i] = null; }
            gotpattern = 1;
            nfile -= 1;
        }
    }
    if (gotpattern == 0) {
        usage("No pattern");
    }
    if (nfile == 0) {
        var fdin: ptr FILE = fdopen(0 as c_int, "r");
        grep_file(fdin, null);
    } else {
        var ffv: i32 = 0;
        unsafe {
            ffv = fflag_g;
            if (nfile > 0) {
                fflag_g = ffv ^ 1;
            }
        }
        for (i = 1; i < argc; i += 1) {
            var ai: ptr c_char = null;
            unsafe { ai = argv[i]; }
            if (ai != null) {
                var f: ptr FILE = fopen(ai, "r");
                if (f == null) {
                    cant(ai);
                } else {
                    grep_file(f, ai);
                    var cl: c_int = fclose(f);
                }
            }
        }
    }
    return 0;
}
