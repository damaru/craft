// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr34456.c
// tags: portable c89 needs-libc gcc-ext
// c-note: <stdlib.h> and qsort are declared in an extern "C" block
// c-note: (qsort is not in c99.sc); sizeof(struct s) spells
// c-note: sizeof(s_t). The global array is renamed arr_s and is a
// c-note: var accessed inside unsafe. Casting the void pointers to
// c-note: ptr s_t and reading fields goes through copied locals in
// c-note: unsafe. The noinline attribute is dropped.
extern "C" {
    fn abort() -> void;
    fn qsort(base: ptr void, nmemb: usize, size: usize, compar: (ptr const void, ptr const void) -> i32) -> void;
}
struct s_t {
    elt: i32,
    compare: (i32) -> i32
}
var errors_g: i32 = 0;
fn debug() -> i32 {
    return 1;
}
fn bad_compare(x: i32) -> i32 {
    return -x;
}
var arr_s: [2]s_t = [s_t { elt: 1, compare: bad_compare }, s_t { elt: -1, compare: bad_compare }];
fn compare(x: ptr const void, y: ptr const void) -> i32 {
    var s1: ptr s_t = null;
    var s2: ptr s_t = null;
    unsafe {
        s1 = x as ptr s_t;
        s2 = y as ptr s_t;
    }
    var compare1: (i32) -> i32 = bad_compare;
    var elt1: i32 = 0;
    var elt2: i32 = 0;
    unsafe {
        compare1 = (*s1).compare;
        elt1 = (*s1).elt;
        elt2 = (*s2).elt;
    }
    if (elt2 != 0 && debug() != 0 && compare1(elt1) != 0) {
        unsafe {
            errors_g = errors_g + 1;
        }
    }
    return compare1(elt2);
}
fn main() -> i32 {
    var base: ptr void = null;
    unsafe {
        base = (&arr_s[0 as usize]) as ptr void;
    }
    qsort(base, 2 as usize, sizeof(s_t), compare);
    var eg: i32 = 0;
    unsafe {
        eg = errors_g;
    }
    if (eg == 0) {
        return 0;
    }
    return 1;
}
