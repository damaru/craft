// source: refs/rust/src/llvm-project/clang/test/Sema/warn-strlcpycat-size.c
// tags: sema
// review: fixed restored the dropped strlcpy(s1+3,..) call site
// c-note: upstream is -verify for -Wstrlcpy-strlcat-size: passing the size of
// the source as the size argument warns. SafeC has no strlcpy/strlcat and
// sizeof does not lower, so the buffers are [N]c_char arrays, the sizes are
// their lengths as constants, and strlcpy/strlcat are i32 stubs; the warned
// calls keep their argument shapes (source size passed). main is added.
type size_t = usize;

fn strlcpy_stub(dst: i32, src: i32, size: usize) -> usize {
    return size;
}

fn strlcat_stub(dst: i32, src: i32, size: usize) -> usize {
    return size;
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
var x: i32 = 0;

fn f() -> i32 {
    var s1: [100]c_char = [0, ..];
    var s2: [200]c_char = [0, ..];
    var s3_desc: i32 = 0;
    var r: usize = 0;
    r += strlcpy_stub(0, 0, 100);
    r += strlcpy_stub(0, 0, 200);
    r += strlcpy_stub(0, s3_desc, (str_len("") + 1) as usize);
    r += strlcat_stub(0, s3_desc, 0);
    r += strlcpy_stub(0, 0, 200);
    r += strlcpy_stub(3, 0, 200);
    r += strlcpy_stub(3, 0, 200); // s1+3 offset destination
    return r as i32 & 0;
}

fn flexible_arrays(s: i32) -> i32 {
    var strv: [3]c_char = [104, 105, 0];
    var sf: Sflex = Sflex { y: 0, x0: 0 };
    var r: i32 = strlcpy_stub(0, 0, 3) as i32;
    return r + sf.y;
}

fn size_1() -> i32 {
    var z: [1]c_char = [0];
    var strv: [3]c_char = [104, 105, 0];
    return strlcpy_stub(0, 0, 3) as i32 + z[0] as i32;
}

fn main() -> i32 {
    return f() + flexible_arrays(0) + size_1() & 0;
}
