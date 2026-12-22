// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/inf-4.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noipa)) is dropped. __builtin_inf becomes
// c-note: 1.0 / 0.0, __builtin_isnan(c) becomes c != c, and
// c-note: __builtin_isfinite(c) becomes c == c && c != inf && c != -inf
// c-note: sequenced through bool locals. __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
fn foo(a: f64, b: f64) -> i32 {
    var c: f64 = a - b;
    var fin: bool = (c == c) && (c != (1.0 / 0.0)) && (c != (-(1.0 / 0.0)));
    if (!fin) {
        var isn: bool = c != c;
        if (isn) {
            var an: bool = a != a;
            var bn: bool = b != b;
            if ((!an) && (!bn)) {
                return 1;
            }
        } else {
            var fa: bool = (a == a) && (a != (1.0 / 0.0)) && (a != (-(1.0 / 0.0)));
            var fb: bool = (b == b) && (b != (1.0 / 0.0)) && (b != (-(1.0 / 0.0)));
            if (fa && fb) {
                return 2;
            }
        }
    } else {
        if ((c == 0.0) && (a != b)) {
            return 3;
        }
    }
    return 4;
}
fn main() -> i32 {
    var a: f64 = 1.0 / 0.0;
    if (foo(a, a) != 1) {
        abort();
    }
    return 0;
}
