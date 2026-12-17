// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/split-path-5.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: statement expressions with __typeof__ are sequenced
// c-note: through ctype_xform; __builtin_strlen becomes the
// cinclude string.h strlen. Octal literals 01/02/03 are spelled
// c-note: decimal 1/2/3. The extern __ctype_ptr__ is a defined
// c-note: var global (extern data has no SafeC form), read in
// c-note: unsafe, with ctype_ptr_g + 1 as the table base (the
// c-note: sizeof(""[x]) term is 1). lastpatchar is read
// c-note: uninitialised in C; it is zero-initialised here.
use st = cinclude("string.h");
var ctype_ptr_g: ptr c_schar = null;
var patlen_g: i32 = 0;
var skip_g: [256]i32 = [0, ..];
var pat_g: ptr c_uchar = null;
fn ctype_xform(v: i32, want: i32, from_v: i32, to_v: i32) -> i32 {
    var tval: i32 = 0;
    unsafe {
        var base: ptr c_schar = ctype_ptr_g;
        var q: ptr c_schar = base + (1 as usize);
        tval = (q[v as usize] as i32);
    }
    if ((tval & 3) == want) {
        return ((v - from_v) + to_v);
    }
    return v;
}
fn bmhi_init(pattern: ptr const c_schar) -> void {
    var pc: ptr const c_char = null;
    var plen: i32 = 0;
    unsafe {
        pc = pattern as ptr const c_char;
        patlen_g = (st.strlen(pc) as i32);
        plen = patlen_g;
    }
    for (var i: i32 = 0; i < plen; i += 1) {
        var pv: c_schar = 0;
        unsafe {
            pv = pattern[i as usize];
        }
        var nv: i32 = ctype_xform((pv as i32), 2, ('a' as i32), ('A' as i32));
        unsafe {
            pat_g[i as usize] = (nv as c_uchar);
        }
    }
    for (var i2: i32 = 0; i2 < (plen - 1); i2 += 1) {
        var uv: c_uchar = 0;
        unsafe {
            uv = pat_g[i2 as usize];
        }
        var nv2: i32 = ctype_xform((uv as i32), 1, ('A' as i32), ('a' as i32));
        unsafe {
            skip_g[nv2 as usize] = ((plen - i2) - 1);
        }
    }
    var lastpatchar: i32 = 0;
    var nv3: i32 = ctype_xform(lastpatchar, 1, ('A' as i32), ('a' as i32));
    unsafe {
        skip_g[nv3 as usize] = 32767;
    }
    for (var i3: i32 = 0; i3 < (plen - 1); i3 += 1) {
    }
}