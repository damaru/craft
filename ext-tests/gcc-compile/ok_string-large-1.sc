// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/string-large-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: PR 78460 comment dropped. __builtin_X calls are
// c-note: rewritten as the plain libc extern decls below
// c-note: (incidental builtins); volatile on the globals is
// c-note: dropped. SIZE1..SIZE4 are helper fns: SIZE1 is
// c-note: usize max, SIZE2 is SIZE1 >> 1, SIZE3 is c_uint max
// c-note: widened to usize, SIZE4 is SIZE3 >> 1. Return-value
// c-note: conversions to ptr void / i32 are explicit as casts
// c-note: inside unsafe.
type size_t = usize;
var v1_g: i32 = 0;
var v2_g: i32 = 0;
var v3_g: i32 = 0;
var v4_g: i32 = 0;
var vp1_g: ptr void = null;
var vp2_g: ptr void = null;
var vp3_g: ptr void = null;
var vp4_g: ptr void = null;
extern "C" {
    fn memchr(a: ptr const void, c: c_int, n: usize) -> ptr void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
    fn memmove(d: ptr void, s: ptr const void, n: usize) -> ptr void;
    fn mempcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
    fn stpncpy(d: ptr c_char, s: ptr const c_char, n: usize) -> ptr c_char;
    fn strndup(s: ptr const c_char, n: usize) -> ptr c_char;
    fn strncasecmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int;
    fn strncat(d: ptr c_char, s: ptr const c_char, n: usize) -> ptr c_char;
    fn strncmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int;
    fn strncpy(d: ptr c_char, s: ptr const c_char, n: usize) -> ptr c_char;
}
fn sz1() -> usize {
    return ((0 as usize) - (1 as usize));
}
fn sz2() -> usize {
    return (sz1() >> (1 as usize));
}
fn sz3() -> usize {
    return (((0 as c_uint) - (1 as c_uint)) as usize);
}
fn sz4() -> usize {
    return (sz3() >> (1 as usize));
}
fn test_memchr(a: ptr const void, b: c_int) -> void {
    unsafe {
        vp1_g = memchr(a, b, sz1());
        vp2_g = memchr(a, b, sz2());
        vp3_g = memchr(a, b, sz3());
        vp4_g = memchr(a, b, sz4());
    }
}
fn test_memcmp(a: ptr const void, b: ptr const void) -> void {
    unsafe {
        v1_g = (memcmp(a, b, sz1()) as i32);
        v2_g = (memcmp(a, b, sz2()) as i32);
        v3_g = (memcmp(a, b, sz3()) as i32);
        v4_g = (memcmp(a, b, sz4()) as i32);
    }
}
fn test_memcpy(a: ptr void, b: ptr const void) -> void {
    unsafe {
        vp1_g = memcpy(a, b, sz1());
        vp2_g = memcpy(a, b, sz2());
        vp3_g = memcpy(a, b, sz3());
        vp4_g = memcpy(a, b, sz4());
    }
}
fn test_memmove(a: ptr void, b: ptr const void) -> void {
    unsafe {
        vp1_g = memmove(a, b, sz1());
        vp2_g = memmove(a, b, sz2());
        vp3_g = memmove(a, b, sz3());
        vp4_g = memmove(a, b, sz4());
    }
}
fn test_mempcpy(a: ptr void, b: ptr const void) -> void {
    unsafe {
        vp1_g = mempcpy(a, b, sz1());
        vp2_g = mempcpy(a, b, sz2());
        vp3_g = mempcpy(a, b, sz3());
        vp4_g = mempcpy(a, b, sz4());
    }
}
fn test_memset(a: ptr void, b: c_int) -> void {
    unsafe {
        vp1_g = memset(a, b, sz1());
        vp2_g = memset(a, b, sz2());
        vp3_g = memset(a, b, sz3());
        vp4_g = memset(a, b, sz4());
    }
}
fn test_stpncpy(a: ptr c_char, b: ptr const c_char) -> void {
    unsafe {
        vp1_g = (stpncpy(a, b, sz1()) as ptr void);
        vp2_g = (stpncpy(a, b, sz2()) as ptr void);
        vp3_g = (stpncpy(a, b, sz3()) as ptr void);
        vp4_g = (stpncpy(a, b, sz4()) as ptr void);
    }
}
fn test_strndup(a: ptr const c_char) -> void {
    unsafe {
        vp1_g = (strndup(a, sz1()) as ptr void);
        vp2_g = (strndup(a, sz2()) as ptr void);
        vp3_g = (strndup(a, sz3()) as ptr void);
        vp4_g = (strndup(a, sz4()) as ptr void);
    }
}
fn test_strncasecmp(a: ptr const c_char, b: ptr const c_char) -> void {
    unsafe {
        v1_g = (strncasecmp(a, b, sz1()) as i32);
        v2_g = (strncasecmp(a, b, sz2()) as i32);
        v3_g = (strncasecmp(a, b, sz3()) as i32);
        v4_g = (strncasecmp(a, b, sz4()) as i32);
    }
}
fn test_strncat(a: ptr c_char, b: ptr const c_char) -> void {
    unsafe {
        vp1_g = (strncat(a, b, sz1()) as ptr void);
        vp2_g = (strncat(a, b, sz2()) as ptr void);
        vp3_g = (strncat(a, b, sz3()) as ptr void);
        vp4_g = (strncat(a, b, sz4()) as ptr void);
    }
}
fn test_strncmp(a: ptr const c_char, b: ptr const c_char) -> void {
    unsafe {
        v1_g = (strncmp(a, b, sz1()) as i32);
        v2_g = (strncmp(a, b, sz2()) as i32);
        v3_g = (strncmp(a, b, sz3()) as i32);
        v4_g = (strncmp(a, b, sz4()) as i32);
    }
}
fn test_strncpy(a: ptr c_char, b: ptr const c_char) -> void {
    unsafe {
        vp1_g = (strncpy(a, b, sz1()) as ptr void);
        vp2_g = (strncpy(a, b, sz2()) as ptr void);
        vp3_g = (strncpy(a, b, sz3()) as ptr void);
        vp4_g = (strncpy(a, b, sz4()) as ptr void);
    }
}
