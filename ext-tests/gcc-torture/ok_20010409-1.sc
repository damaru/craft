// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010409-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __SIZE_TYPE__ resolves to usize; extern strlen kept as a hand
// c-note: declaration; string literals passed to SafeC fns are named str
// c-note: constants converted with raw_ptr inside unsafe; pointer fields and
// c-note: indexing are wrapped in unsafe. The function named test in C is
// c-note: renamed test_fn because test is a SafeC keyword.
extern "C" {
    fn strlen(s: ptr const c_char) -> usize;
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct A { a: i32, b: i32 }
struct B { a: ptr ptr A, b: i32 }
var a: ptr A = null;
var b: i32 = 1;
var c: i32 = 0;
var d: [1]B = [B { a: null, b: 0 }];

fn foo(x: ptr A, y: ptr const c_char, z: i32) -> void {
    unsafe {
        c = (y[4] as i32) + z * 25;
    }
}

fn bar(v: ptr const c_char, w: i32, x: i32, y: ptr const c_char, z: i32) -> ptr A {
    if w != 0 {
        abort();
    }
    exit(0);
    return null;
}

fn test_fn(x: ptr const c_char, y: ptr i32) -> void {
    const ts: str = "test";
    unsafe {
        foo(d[0].a[d[0].b as usize], raw_ptr(ts) as ptr const c_char, 200);
        var w: i32 = 0;
        if b != 0 {
            w = 0;
        } else {
            w = 65536;
        }
        d[0].a[d[0].b as usize] = bar(x, w, strlen(x) as i32, raw_ptr(ts) as ptr const c_char, 201);
        (*(d[0].a[d[0].b as usize])).a += 1;
        if y != null {
            (*(d[0].a[d[0].b as usize])).b = *y;
        }
    }
}

fn main() -> i32 {
    unsafe {
        d[0].b = 0;
        d[0].a = (&a) as ptr ptr A;
    }
    const es: str = "";
    unsafe {
        test_fn(raw_ptr(es) as ptr const c_char, null);
    }
    return 0;
}
