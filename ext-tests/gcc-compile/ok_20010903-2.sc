// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010903-2.c
// tags: portable c89 gcc-ext
// c-note: the nested inline try is lifted to a top-level try_fn taking
// c-note: response explicitly (SafeC has no nested functions); it is
// c-note: defined before rpmatch. The extern declaration of rpmatch is
// c-note: dropped in favor of the definition. The static local yesre
// c-note: becomes the file-scope var yesre_g, accessed in unsafe.
extern "C" {
    fn __dummy(preg: ptr void, strg: ptr const c_char) -> i32;
}
var yesre_g: ptr void = null;
fn try_fn(re: ptr void, response: ptr const c_char) -> i32 {
    return __dummy(re, response);
}
fn rpmatch(response: ptr const c_char) -> i32 {
    var re: ptr void = null;
    unsafe {
        re = (&yesre_g) as ptr void;
    }
    return try_fn(re, response);
}
