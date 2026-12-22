// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr20601-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noreturn/noinline attributes are dropped; foo stays an
// c-note: infinite loop. sizeof(t.t2) becomes sizeof([4096]c_char) and
// c-note: (unsigned int)-1 is spelled ((0 as c_uint) - (1 as c_uint)).
// c-note: The string table g becomes a const [4][3]c_char table plus a
// c-note: local array of ptr c_char built in main from element addresses;
// c-note: char ** globals c/e and the struct T global t are accessed
// c-note: only inside unsafe through copied pointers. e[0][1] dispatch
// c-note: becomes a match on that byte widened to i32. The "/bin/sh"
// c-note: literal becomes a named const c_char array.
struct T { t1: ptr c_char, t2: [4096]c_char, t3: ptr ptr c_char }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a_arr: [5]i32 = [0, ..];
var b_glob: i32 = 0;
var c_glob: ptr ptr c_char = null;
var d_glob: i32 = 0;
var e_glob: ptr ptr c_char = null;
var t_glob: T = T { t1: null, t2: [0, ..], t3: null };
var f_arr: [16]ptr c_char = [null, ..];
const g_strs: [4][3]c_char = [['a' as c_char, 0, 0], ['-' as c_char, 'u' as c_char, 0], ['b' as c_char, 0, 0], ['c' as c_char, 0, 0]];
const sh_str: [8]c_char = ['/' as c_char, 'b' as c_char, 'i' as c_char, 'n' as c_char, '/' as c_char, 's' as c_char, 'h' as c_char, 0];
fn foo() -> void {
    while (true) { }
}
fn bar(x: ptr c_char, y: c_uint) -> ptr c_char {
    return null;
}
fn baz(x: ptr c_char, y: c_uint) -> ptr c_char {
    var sz: usize = sizeof([4096]c_char);
    if (sz != (((0 as c_uint) - (1 as c_uint)) as usize) && (y as usize) > sz) {
        foo();
    }
    return bar(x, y);
}
fn setup1(x: i32) -> i32 {
    var tp: ptr c_char = null;
    unsafe { tp = (&t_glob.t2[0]) as ptr c_char; }
    var br: ptr c_char = baz(tp, 4096);
    if (br == null) {
        baz(tp, 4096);
    }
    if ((x & 512) != 0) {
        var ip: ptr ptr c_char = null;
        var ep: ptr ptr c_char = null;
        unsafe {
            ip = e_glob;
            d_glob += 1;
            ep = (&f_arr[0]) as ptr ptr c_char;
            e_glob = ep;
        }
        var t1p: ptr c_char = null;
        unsafe { t1p = t_glob.t1; }
        var has: bool = false;
        unsafe {
            if (t1p != null) {
                has = (*t1p) != (0 as c_char);
            }
        }
        if (has) {
            unsafe { ep[0] = t1p; }
        } else {
            abort();
        }
        var hp: ptr ptr c_char = null;
        unsafe { hp = ep + 1; }
        while (true) {
            var hv: ptr c_char = null;
            unsafe {
                hv = *ip;
                *hp = *ip;
                ip = ip + 1;
                hp = hp + 1;
            }
            if (hv == null) { break; }
        }
    }
    return 1;
}
fn setup2() -> i32 {
    var j: i32 = 1;
    unsafe {
        e_glob = c_glob + 1;
        d_glob = b_glob - 1;
    }
    while (true) {
        var dv: i32 = 0;
        var ep: ptr ptr c_char = null;
        unsafe {
            dv = d_glob;
            ep = e_glob;
        }
        var cont: bool = false;
        if (dv > 0) {
            var firstch: c_char = 0;
            unsafe {
                var s0: ptr c_char = ep[0];
                firstch = s0[0];
            }
            if (firstch == ('-' as c_char)) { cont = true; }
        }
        if (!cont) { break; }
        var ch1: c_char = 0;
        var ch2: c_char = 0;
        unsafe {
            var s0b: ptr c_char = ep[0];
            ch1 = s0b[1];
            ch2 = s0b[2];
        }
        if (ch1 != (0 as c_char) && ch2 != (0 as c_char)) { abort(); }
        match (ch1 as i32) {
            117 => {
                var nextp: ptr c_char = null;
                unsafe { nextp = ep[1]; }
                if (nextp == null) { abort(); }
                unsafe {
                    t_glob.t3 = (&ep[1]) as ptr ptr c_char;
                    d_glob -= 1;
                    e_glob = ep + 1;
                }
            }
            80 => {
                j |= 4096;
            }
            45 => {
                unsafe {
                    d_glob -= 1;
                    e_glob = ep + 1;
                }
                if (j == 1) { j |= 1536; }
                return j;
            }
            default => { }
        }
        unsafe {
            var cur: ptr ptr c_char = e_glob;
            d_glob -= 1;
            e_glob = cur + 1;
        }
    }
    var dv2: i32 = 0;
    unsafe { dv2 = d_glob; }
    if (dv2 > 0 && (j & 1) == 0) { abort(); }
    return j;
}
fn main() -> i32 {
    var gptrs: [4]ptr c_char = [(&g_strs[0][0]) as ptr c_char, (&g_strs[1][0]) as ptr c_char, (&g_strs[2][0]) as ptr c_char, (&g_strs[3][0]) as ptr c_char];
    unsafe {
        c_glob = (&gptrs[0]) as ptr ptr c_char;
        b_glob = 4;
    }
    var xv: i32 = setup2();
    unsafe { t_glob.t1 = (&sh_str[0]) as ptr c_char; }
    setup1(xv);
    if ((xv & 1024) != 0) {
        var av: i32 = 0;
        unsafe { av = a_arr[4]; }
        if (av == 0) { abort(); }
    }
    exit(0);
    return 0;
}
