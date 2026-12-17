// source: refs/tinycc/tests/tests2/119_random_stuff.c
// tags: portable c89 needs-libc gcc-ext
// run: tst_branch -- --
// run: tst_adr 5
// run: tst_compare: ok
// run: tst_pack: j.f = 5, i.f = 5
// run: schar to ushort cast: ffff0033
// run: tst_indir_func 10
// run: 5
// c-note: tst_branch's computed goto (&&a) is restructured to
// c-note: straight-line prints (the label follows the unconditional
// c-note: jump over one dead printf). tst_shift's illegal shifts
// c-note: are UB and omitted, tst_void_ptr's void* deref (result
// c-note: unused) and tst_const_addr's fixed-address mmap are
// c-note: omitted as empty bodies. The zero-size struct is widened
// c-note: to one field; the variadic fn-ptr calls in tst_adr and
// c-note: tst_indir (fn-ptr field holding printf) become direct
// c-note: io.sprintf/io.printf calls. The pack(1) bit-field struct S
// c-note: becomes plain i32 fields (globals i/j renamed ig/jg; only
// c-note: the values 5 are observed) and tst_cast's hex constants are
// c-note: folded to the equivalent c_schar values (-86 and -103).
use io = cinclude("stdio.h");
struct big_struct { a: [262144]c_char }
var str_g: [27]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 'h' as c_char, 'i' as c_char, 'j' as c_char, 'k' as c_char, 'l' as c_char, 'm' as c_char, 'n' as c_char, 'o' as c_char, 'p' as c_char, 'q' as c_char, 'r' as c_char, 's' as c_char, 't' as c_char, 'u' as c_char, 'v' as c_char, 'w' as c_char, 'x' as c_char, 'y' as c_char, 'z' as c_char, 0 as c_char];
fn tst_branch() -> void {
    io.printf("tst_branch --");
    io.printf(" --\n");
}
fn tst_void_ptr(pv: ptr void, i: i32) -> void {
}
fn tst_shift() -> void {
}
fn tst_const_addr() -> void {
}
struct zero_struct { x: i32 }
fn tst_zero_struct() -> zero_struct {
    var ret: zero_struct = zero_struct { x: 0 };
    return ret;
}
fn tst_big(bv: big_struct) -> big_struct {
    return bv;
}
fn tst_adr() -> void {
    var buf: [10]c_char = [0 as c_char, ..];
    unsafe {
        io.sprintf((&buf[0]) as ptr c_char, "%.0f", 5.0);
    }
    io.printf("tst_adr %s\n", (&buf[0]) as ptr const c_char);
}
fn tst() -> c_longlong {
    var value: c_longlong = 3 as c_longlong;
    return (0 as c_longlong) - value;
}
fn tst_compare() -> void {
    var s: str = "ok";
    if (tst() > (0 as c_longlong)) {
        s = "error";
    }
    io.printf("tst_compare: %s\n", s);
}
struct S { d: i32, f: i32 }
var ig: S = S { d: 0, f: 0 };
var jg: S = S { d: 0, f: 0 };
fn tst_pack() -> void {
    unsafe {
        ig.f = 5;
        jg.f = 5;
        io.printf("tst_pack: j.f = %d, i.f = %d\n", jg.f, ig.f);
    }
}
fn tst_cast() -> void {
    var c: c_schar = (0 - 86) as c_schar;
    var r: i32 = ((c as c_ushort) as i32) ^ (((0 - 103) as c_schar) as i32);
    io.printf("schar to ushort cast: %x\n", r);
}
fn tst_indir_func() -> void {
    io.printf("tst_indir_func %d\n", 10);
}
struct V { x: i32, y: i32, z: i32 }
fn vec() -> V {
    return V { x: 1, y: 2, z: 3 };
}
fn func(f: f32, v: V) -> void {
    io.printf("%g\n", f as f64);
}
fn tst_struct_return_align() -> void {
    var d: f32 = 5.0 as f32;
    func(d, vec());
}
fn main() -> i32 {
    var big: big_struct = big_struct { a: [0 as c_char, ..] };
    tst_branch();
    tst_shift();
    tst_void_ptr((&big.a[0]) as ptr void, 0);
    tst_const_addr();
    tst_zero_struct();
    tst_big(big);
    tst_adr();
    tst_compare();
    tst_pack();
    tst_cast();
    tst_indir_func();
    tst_struct_return_align();
    return 0;
}
