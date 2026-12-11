// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/defined-syshdr.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -Wexpansion-to-defined; the test checks that the
// c-note: "may not be portable" warning for a macro expanding into a defined
// c-note: operator is suppressed inside a system header (line markers with
// c-note: flag 3) and issued outside it. Hand-expanded (SafeC has no
// c-note: preprocessor): FOO is never defined, so both defined_outside_sys_hdr
// c-note: and defined_inside_sys_hdr expand to 0 and neither #if fires.
// c-note: The trailing int x; is kept as a zero-initialised var. main is
// c-note: added (compile-only C file, no main).
var x: i32 = 0;
fn main() -> i32 {
    return 0;
}
