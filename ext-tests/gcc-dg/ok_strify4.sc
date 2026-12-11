// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/strify4.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run; S(S(TAB)) with TAB a real tab char must stringify
// c-note: without octal escaping, giving "\"\\\"\t\\\"\"" checked by
// c-note: strcmp; #if DEBUG undefined (puts empty macro). SafeC has no
// c-note: preprocessor, so S/TAB/#if are hand-resolved: a is that
// c-note: literal bound as named const str (tab spelled \t), err()
// c-note: becomes abort() alone, strcmp/abort are extern "C" fns,
// c-note: main(argc,argv) kept as in C.
extern "C" {
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn abort() -> void;
}
const a: str = "\"\\\"\t\\\"\"";
const exp_s: str = "\"\\\"\t\\\"\"";
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    if (strcmp(raw_ptr(a) as ptr const c_char, raw_ptr(exp_s) as ptr const c_char) != 0) {
        abort();
    }
    return 0;
}
