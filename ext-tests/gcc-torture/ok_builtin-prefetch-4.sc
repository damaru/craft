// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtin-prefetch-4.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: each __builtin_prefetch call is replaced by evaluating its first
// c-note: argument as a statement (assignment, pre/post inc/dec, or function
// c-note: call), which is the side effect this test checks; the rw/locality
// c-note: arguments are dropped. The global named ptr is renamed globp
// c-note: (ptr is a SafeC type prefix), and it is assigned in main inside
// c-note: unsafe from &arr[0] + 20 (no item-level borrowing of a var global).
// c-note: Pointer parameters are copied to locals before +/- 1 (parameters
// c-note: are immutable bindings).

extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var arr: [100]i32 = [0, ..];
var globp: ptr i32 = null;
var arrindex: i32 = 4;
var getptrcnt: i32 = 0;
var getintcnt: i32 = 0;
fn assign_arg_ptr(p: ptr i32) -> i32 {
    var q: ptr i32 = p;
    if (q == p) { return 1; }
    return 0;
}
fn assign_glob_ptr() -> i32 {
    var q: ptr i32 = null;
    var gp: ptr i32 = null;
    unsafe { q = globp; gp = globp; }
    if (q == gp) { return 1; }
    return 0;
}
fn assign_arg_idx(p: ptr i32, i: i32) -> i32 {
    var j: i32 = i;
    if (j == i) { return 1; }
    return 0;
}
fn assign_glob_idx() -> i32 {
    var j: i32 = 0;
    var ai: i32 = 0;
    unsafe { ai = arrindex; j = ai; }
    if (j == ai) { return 1; }
    return 0;
}
fn preinc_arg_ptr(p: ptr i32) -> i32 {
    var pp: ptr i32 = p;
    var q: ptr i32 = null;
    unsafe { q = pp + 1; pp = pp + 1; }
    if (pp == q) { return 1; }
    return 0;
}
fn preinc_glob_ptr() -> i32 {
    var q: ptr i32 = null;
    var gp: ptr i32 = null;
    unsafe { q = globp + 1; globp = globp + 1; gp = globp; }
    if (gp == q) { return 1; }
    return 0;
}
fn postinc_arg_ptr(p: ptr i32) -> i32 {
    var pp: ptr i32 = p;
    var q: ptr i32 = null;
    unsafe { q = pp + 1; pp = pp + 1; }
    if (pp == q) { return 1; }
    return 0;
}
fn postinc_glob_ptr() -> i32 {
    var q: ptr i32 = null;
    var gp: ptr i32 = null;
    unsafe { q = globp + 1; globp = globp + 1; gp = globp; }
    if (gp == q) { return 1; }
    return 0;
}
fn predec_arg_ptr(p: ptr i32) -> i32 {
    var pp: ptr i32 = p;
    var q: ptr i32 = null;
    unsafe { q = pp - 1; pp = pp - 1; }
    if (pp == q) { return 1; }
    return 0;
}
fn predec_glob_ptr() -> i32 {
    var q: ptr i32 = null;
    var gp: ptr i32 = null;
    unsafe { q = globp - 1; globp = globp - 1; gp = globp; }
    if (gp == q) { return 1; }
    return 0;
}
fn postdec_arg_ptr(p: ptr i32) -> i32 {
    var pp: ptr i32 = p;
    var q: ptr i32 = null;
    unsafe { q = pp - 1; pp = pp - 1; }
    if (pp == q) { return 1; }
    return 0;
}
fn postdec_glob_ptr() -> i32 {
    var q: ptr i32 = null;
    var gp: ptr i32 = null;
    unsafe { q = globp - 1; globp = globp - 1; gp = globp; }
    if (gp == q) { return 1; }
    return 0;
}
fn preinc_arg_idx(p: ptr i32, var i: i32) -> i32 {
    var j: i32 = i + 1;
    i = i + 1;
    if (i == j) { return 1; }
    return 0;
}
fn preinc_glob_idx() -> i32 {
    var j: i32 = 0;
    var ai: i32 = 0;
    unsafe { ai = arrindex; }
    j = ai + 1;
    unsafe { arrindex = arrindex + 1; ai = arrindex; }
    if (ai == j) { return 1; }
    return 0;
}
fn postinc_arg_idx(p: ptr i32, var i: i32) -> i32 {
    var j: i32 = i + 1;
    i = i + 1;
    if (i == j) { return 1; }
    return 0;
}
fn postinc_glob_idx() -> i32 {
    var j: i32 = 0;
    var ai: i32 = 0;
    unsafe { ai = arrindex; }
    j = ai + 1;
    unsafe { arrindex = arrindex + 1; ai = arrindex; }
    if (ai == j) { return 1; }
    return 0;
}
fn predec_arg_idx(p: ptr i32, var i: i32) -> i32 {
    var j: i32 = i - 1;
    i = i - 1;
    if (i == j) { return 1; }
    return 0;
}
fn predec_glob_idx() -> i32 {
    var j: i32 = 0;
    var ai: i32 = 0;
    unsafe { ai = arrindex; }
    j = ai - 1;
    unsafe { arrindex = arrindex - 1; ai = arrindex; }
    if (ai == j) { return 1; }
    return 0;
}
fn postdec_arg_idx(p: ptr i32, var i: i32) -> i32 {
    var j: i32 = i - 1;
    i = i - 1;
    if (i == j) { return 1; }
    return 0;
}
fn postdec_glob_idx() -> i32 {
    var j: i32 = 0;
    var ai: i32 = 0;
    unsafe { ai = arrindex; }
    j = ai - 1;
    unsafe { arrindex = arrindex - 1; ai = arrindex; }
    if (ai == j) { return 1; }
    return 0;
}

fn getptr(p: ptr i32) -> ptr i32 {
    var r: ptr i32 = null;
    unsafe {
        getptrcnt = getptrcnt + 1;
        r = p + 1;
    }
    return r;
}
fn funccall_arg_ptr(p: ptr i32) -> i32 {
    var r: ptr i32 = getptr(p);
    var c: i32 = 0;
    unsafe { c = getptrcnt; }
    if (c == 1) { return 1; }
    return 0;
}
fn getint(i: i32) -> i32 {
    unsafe {
        getintcnt = getintcnt + 1;
    }
    return i + 1;
}
fn funccall_arg_idx(p: ptr i32, i: i32) -> i32 {
    var ix: i32 = getint(i);
    var c: i32 = 0;
    unsafe { c = getintcnt; }
    if (c == 1) { return 1; }
    return 0;
}
fn main() -> i32 {
    var gp: ptr i32 = null;
    unsafe {
        gp = (&arr[0]) as ptr i32;
        globp = gp + 20;
        gp = globp;
    }
    if (assign_arg_ptr(gp) == 0) { abort(); }
    if (assign_glob_ptr() == 0) { abort(); }
    if (assign_arg_idx(gp, 4) == 0) { abort(); }
    if (assign_glob_idx() == 0) { abort(); }
    if (preinc_arg_ptr(gp) == 0) { abort(); }
    if (preinc_glob_ptr() == 0) { abort(); }
    if (postinc_arg_ptr(gp) == 0) { abort(); }
    if (postinc_glob_ptr() == 0) { abort(); }
    if (predec_arg_ptr(gp) == 0) { abort(); }
    if (predec_glob_ptr() == 0) { abort(); }
    if (postdec_arg_ptr(gp) == 0) { abort(); }
    if (postdec_glob_ptr() == 0) { abort(); }
    if (preinc_arg_idx(gp, 3) == 0) { abort(); }
    if (preinc_glob_idx() == 0) { abort(); }
    if (postinc_arg_idx(gp, 3) == 0) { abort(); }
    if (postinc_glob_idx() == 0) { abort(); }
    if (predec_arg_idx(gp, 3) == 0) { abort(); }
    if (predec_glob_idx() == 0) { abort(); }
    if (postdec_arg_idx(gp, 3) == 0) { abort(); }
    if (postdec_glob_idx() == 0) { abort(); }
    if (funccall_arg_ptr(gp) == 0) { abort(); }
    if (funccall_arg_idx(gp, 3) == 0) { abort(); }
    exit(0);
    return 0;
}
