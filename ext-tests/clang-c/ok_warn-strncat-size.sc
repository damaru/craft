// source: refs/rust/src/llvm-project/clang/test/Sema/warn-strncat-size.c
// tags: sema
// review: fixed restored the two dropped strncat call sites
// c-note: upstream is -verify for -Wstrncat-size: a size argument taken from
// the source (or too large for the destination) warns. SafeC has no strncat
// and sizeof does not lower, so dest/src are [N]c_char arrays, sizes are
// their lengths as constants, and strncat is an i32 stub; the warned calls
// keep their argument shapes. main is added for the run-mode area.
type size_t = usize;

fn strncat_stub(dst: i32, src: i32, n: usize) -> i32 {
    return n as i32;
}

fn str_len(s: str) -> usize {
    return 0;
}

struct S4 {
    f10: c_char,
    f20: c_char,
}

struct Sflex {
    y: i32,
    x0: c_char,
}

var s4: S4 = S4 { f10: 0, f20: 0 };
var s1: [100]c_char = [0, ..];
var s2: [200]c_char = [0, ..];
var x: i32 = 0;

fn test_strncat(src_desc: i32) -> i32 {
    var dest: [10]c_char = [0, ..];
    var r: i32 = 0;
    r += strncat_stub(0, 0, 8);
    r += strncat_stub(0, 0, 9);
    r += strncat_stub(0, src_desc, 0);
    r += strncat_stub(0, src_desc, 200);
    r += strncat_stub(0, 0, 10);
    r += strncat_stub(0, 0, 10); // sizeof(dest) - strlen(dest)
    r += strncat_stub(3, 0, 200); // (*s5)->f2[x]
    r += strncat_stub(3, 0, 200); // s1+3
    r += strncat_stub(0, 0, 200); // s4.f1
    return r;
}

fn flexible_arrays(s: i32) -> i32 {
    var strv: [3]c_char = [104, 105, 0];
    var sf: Sflex = Sflex { y: 0, x0: 0 };
    return strncat_stub(0, 0, 3) + sf.y;
}

fn size_1() -> i32 {
    var z: [1]c_char = [0];
    var strv: [3]c_char = [104, 105, 0];
    return strncat_stub(0, 0, 1) + z[0] as i32;
}

fn f(s_desc: i32, d_desc: i32) -> i32 {
    return strncat_stub(d_desc, s_desc, 0);
}

fn main() -> i32 {
    return (test_strncat(0) + flexible_arrays(0) + size_1() + f(0, 0)) & 0;
}
