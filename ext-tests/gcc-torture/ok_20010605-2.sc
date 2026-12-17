// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010605-2.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __complex__ types and __real__/__imag__ have no SafeC spelling;
// c-note: each complex value becomes a struct with re/im fields and long
// c-note: double maps to f64. K&R forward declarations are normalized.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct CpxD { re: f64, im: f64 }
struct CpxF { re: f32, im: f32 }

fn foo(x: CpxD) -> void {
    if x.re != 1.0 || x.im != 2.0 {
        abort();
    }
}

fn bar(x: CpxF) -> void {
    if x.re != (3.0 as f32) || x.im != (4.0 as f32) {
        abort();
    }
}

fn baz(x: CpxD) -> void {
    if x.re != 5.0 || x.im != 6.0 {
        abort();
    }
}

fn main() -> i32 {
    var x: CpxD = CpxD { re: 0.0, im: 0.0 };
    x.re = 1.0;
    x.im = 2.0;
    foo(x);
    var y: CpxF = CpxF { re: 0.0 as f32, im: 0.0 as f32 };
    y.re = 3.0 as f32;
    y.im = 4.0 as f32;
    bar(y);
    var z: CpxD = CpxD { re: 0.0, im: 0.0 };
    z.re = 5.0;
    z.im = 6.0;
    baz(z);
    exit(0);
    return 0;
}
