// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010915-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: args string literals become writable local char arrays because s
// c-note: may assign through char* and pointer arithmetic reaches the
// c-note: terminator; __builtin_strcmp is replaced by extern strcmp; check++
// c-note: is sequenced with its short-circuit only reached when strcmp == 0;
// c-note: *g++ is split into store then pointer increment; while (++o < argc)
// c-note: is pre-incremented before the loop; pointer parameter pp is copied
// c-note: to a local pointer in s before the assignment.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
var u: ptr c_char = null;
var h: ptr c_char = null;
var check: i32 = 0;
var o: i32 = 0;

fn x(argc: i32, argv: ptr ptr c_char) -> i32 {
    var opt: i32 = 0;
    var g: ptr c_char = null;
    var p: ptr c_char = null;
    unsafe {
        if argc > o && argc > 2 && argv[o as usize] != null {
            g = s(argv[o as usize], (&p) as ptr ptr c_char);
            if g != null {
                *g = 0 as c_char;
                g = g + 1;
                h = s(g, (&p) as ptr ptr c_char);
                if g == p {
                    h = m(g);
                }
            }
            u = s(argv[o as usize], (&p) as ptr ptr c_char);
            if argv[o as usize] == p {
                u = m(argv[o as usize]);
            }
        } else {
            abort();
        }
        o += 1;
        while o < argc {
            if r(argv[o as usize]) == 0 {
                return 1;
            }
            o += 1;
        }
        return 0;
    }
}

fn m(x: ptr c_char) -> ptr c_char {
    abort();
    return null;
}

fn s(v: ptr c_char, pp: ptr ptr c_char) -> ptr c_char {
    const a_s: str = "a";
    unsafe {
        if strcmp(v as ptr const c_char, raw_ptr(a_s) as ptr const c_char) != 0 {
            abort();
        }
        var old: i32 = check;
        check = check + 1;
        if old > 1 {
            abort();
        }
        var q: ptr ptr c_char = pp;
        *q = v + 1;
        return null;
    }
}

fn r(f: ptr const c_char) -> i32 {
    var q: ptr const c_char = f;
    unsafe {
        if q[0] != c[0] || q[1] != c[1] || cnt > 3 {
            abort();
        }
        c[0] = (c[0] as i32 + 1) as c_char;
        cnt += 1;
        return 1;
    }
}

var c: [2]c_char = ['b' as c_char, 0 as c_char];
var cnt: i32 = 0;

fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var sa: [2]c_char = ['a' as c_char, 0 as c_char];
    var sb: [2]c_char = ['b' as c_char, 0 as c_char];
    var sc: [2]c_char = ['c' as c_char, 0 as c_char];
    var sd: [2]c_char = ['d' as c_char, 0 as c_char];
    var se: [2]c_char = ['e' as c_char, 0 as c_char];
    var args: [5]ptr c_char = [null, null, null, null, null];
    args[0] = (&sa[0]) as ptr c_char;
    args[1] = (&sb[0]) as ptr c_char;
    args[2] = (&sc[0]) as ptr c_char;
    args[3] = (&sd[0]) as ptr c_char;
    args[4] = (&se[0]) as ptr c_char;
    unsafe {
        if x(5, (&args[0]) as ptr ptr c_char) != 0 || check != 2 || o != 5 {
            abort();
        }
    }
    exit(0);
    return 0;
}
