// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strnlen.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: GCC builtins harness test translated standalone
// c-note: (main_test as a plain fn, no main invented). The A macro
// c-note: (__builtin_printf with __LINE__/#expr, then abort)
// c-note: becomes a plain if-not abort check (the printf has no
// c-note: checker-visible effect). NOIPA attributes are dropped.
// c-note: PTRDIFF_MAX is built as ((1 as usize) << 63) - 1 and
// c-note: SIZE_MAX/(size_t)-1 as 0 - 1 (wrapping usize); the
// c-note: (size_t)"" arguments are concretized to 0, one of the
// c-note: values the range assertions are stated for. String
// c-note: literals become const c_char arrays; i++/n++ in the
// c-note: side-effect test are sequenced before the calls.
extern "C" {
    fn abort() -> void;
    fn strnlen(s: ptr const c_char, n: usize) -> usize;
}
const e_arr: [1]c_char = [0];
const s1a: [2]c_char = ['1' as c_char, 0];
const s12: [3]c_char = ['1' as c_char, '2' as c_char, 0];
const s123: [4]c_char = ['1' as c_char, '2' as c_char, '3' as c_char, 0];
const s1234: [5]c_char = ['1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, 0];
fn tst_cst() -> void {
    var pmax: usize = ((1 as usize) << 63) - (1 as usize);
    var smax: usize = (0 as usize) - (1 as usize);
    var neg2: usize = smax - (2 as usize);
    var ep: ptr const c_char = (&e_arr[0]) as ptr const c_char;
    var s1p: ptr const c_char = (&s1a[0]) as ptr const c_char;
    var s123p: ptr const c_char = (&s123[0]) as ptr const c_char;
    if (!(strnlen(ep, (0 as usize)) == (0 as usize))) { abort(); }
    if (!(strnlen(ep, (1 as usize)) == (0 as usize))) { abort(); }
    if (!(strnlen(ep, (9 as usize)) == (0 as usize))) { abort(); }
    if (!(strnlen(ep, pmax) == (0 as usize))) { abort(); }
    if (!(strnlen(ep, smax) == (0 as usize))) { abort(); }
    if (!(strnlen(ep, smax) == (0 as usize))) { abort(); }
    if (!(strnlen(s1p, (0 as usize)) == (0 as usize))) { abort(); }
    if (!(strnlen(s1p, (1 as usize)) == (1 as usize))) { abort(); }
    if (!(strnlen(s1p, (9 as usize)) == (1 as usize))) { abort(); }
    if (!(strnlen(s1p, pmax) == (1 as usize))) { abort(); }
    if (!(strnlen(s1p, smax) == (1 as usize))) { abort(); }
    if (!(strnlen(s1p, neg2) == (1 as usize))) { abort(); }
    if (!(strnlen(s123p, (0 as usize)) == (0 as usize))) { abort(); }
    if (!(strnlen(s123p, (1 as usize)) == (1 as usize))) { abort(); }
    if (!(strnlen(s123p, (2 as usize)) == (2 as usize))) { abort(); }
    if (!(strnlen(s123p, (3 as usize)) == (3 as usize))) { abort(); }
    if (!(strnlen(s123p, (9 as usize)) == (3 as usize))) { abort(); }
    if (!(strnlen(s123p, pmax) == (3 as usize))) { abort(); }
    if (!(strnlen(s123p, smax) == (3 as usize))) { abort(); }
    if (!(strnlen(s123p, neg2) == (3 as usize))) { abort(); }
}
fn tst_range(x: usize) -> void {
    var r03: usize = x & (3 as usize);
    var r13: usize = r03 | (1 as usize);
    var r23: usize = r03 | (2 as usize);
    var ep: ptr const c_char = (&e_arr[0]) as ptr const c_char;
    var s1p: ptr const c_char = (&s1a[0]) as ptr const c_char;
    var s12p: ptr const c_char = (&s12[0]) as ptr const c_char;
    var s123p: ptr const c_char = (&s123[0]) as ptr const c_char;
    var s1234p: ptr const c_char = (&s1234[0]) as ptr const c_char;
    if (!(strnlen(ep, r03) == (0 as usize))) { abort(); }
    if (!(strnlen(s1p, r03) <= (1 as usize))) { abort(); }
    if (!(strnlen(s12p, r03) <= (2 as usize))) { abort(); }
    if (!(strnlen(s123p, r03) <= (3 as usize))) { abort(); }
    if (!(strnlen(s1234p, r03) <= (3 as usize))) { abort(); }
    if (!(strnlen(ep, r13) == (0 as usize))) { abort(); }
    if (!(strnlen(s1p, r13) == (1 as usize))) { abort(); }
    if (!(strnlen(s12p, r13) <= (2 as usize))) { abort(); }
    if (!(strnlen(s123p, r13) <= (3 as usize))) { abort(); }
    if (!(strnlen(s1234p, r13) <= (3 as usize))) { abort(); }
    if (!(strnlen(ep, r23) == (0 as usize))) { abort(); }
    if (!(strnlen(s1p, r23) == (1 as usize))) { abort(); }
    if (!(strnlen(s12p, r23) == (2 as usize))) { abort(); }
    if (!(strnlen(s123p, r23) <= (3 as usize))) { abort(); }
    if (!(strnlen(s1234p, r23) <= (3 as usize))) { abort(); }
}
fn tst_side(x: usize) -> void {
    var r03: usize = x & (3 as usize);
    var r23: usize = r03 | (2 as usize);
    var n: usize = r23;
    var i: i32 = 0;
    var s1234p: ptr const c_char = (&s1234[0]) as ptr const c_char;
    unsafe {
        var off: usize = i as usize;
        i = i + 1;
        if (!(strnlen(s1234p + off, n) <= (3 as usize))) { abort(); }
    }
    if (!(i == 1)) { abort(); }
    var nold: usize = n;
    n = n + (1 as usize);
    if (!(strnlen(s1234p, nold) <= (3 as usize))) { abort(); }
    if (!(n == r23 + (1 as usize))) { abort(); }
}
fn main_test() -> void {
    tst_cst();
    tst_range((0 as usize));
    tst_side((0 as usize));
}
