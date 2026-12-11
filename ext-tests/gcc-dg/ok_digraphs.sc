// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/digraphs.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do run -std=c99; fully tests the 6 digraphs, four pasted via
// c-note: glue(x, y) = x ## y to check digraph pasting, plus the str(x) = #x
// c-note: stringification. Hand-expanded (SafeC has no digraphs, no ##
// c-note: pasting and no #-stringification): glue(<, %) = { and glue(%, >) =
// c-note: } are main's braces; di_str glue(<, :)glue(:, >) = str(%:%:<::><%%>%:)
// c-note: assigns the stringified spelling "%:%:<::><%%>%:"; the
// c-note: glue(str, cmp) (di_str, ...) check becomes strcmp(di_str, ...),
// c-note: and err(str) (puts + abort) runs when it fails. #if DEBUG is false
// c-note: (DEBUG undefined), so puts is the empty macro and the puts call in
// c-note: err is dropped, leaving abort(). No output is printed.
extern "C" {
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn abort() -> void;
}
const di_str: str = "%:%:<::><%%>%:";
const expect: str = "%:%:<::><%%>%:";
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    if (strcmp(raw_ptr(di_str) as ptr const c_char, raw_ptr(expect) as ptr const c_char) != 0) {
        abort();
    }
    return 0;
}
