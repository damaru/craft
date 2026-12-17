// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000818-1.c
// tags: portable c89
// c-note: long double maps to f64 (SafeC has no wider float type); the
// c-note: anonymous struct is named anon_s.
struct anon_s { t: f64 }
fn foo(x: f64) -> void {
    var y: anon_s = anon_s { t: x };
}
