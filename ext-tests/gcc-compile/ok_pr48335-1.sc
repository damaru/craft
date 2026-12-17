// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr48335-1.c
// tags: portable c89
// c-note: byte stores through (char *)&s.d are byte-pointer writes
// c-note: inside unsafe; bar is an extern "C" declaration.
struct S {
    d: f32
}
extern "C" {
    fn bar(v: S) -> void;
}
fn f0(x: i32) -> void {
    var s: S = S { d: 0.0 };
    unsafe {
        var p: ptr c_char = (&s.d) as ptr c_char;
        p[0] = x as c_char;
    }
    s.d = s.d * 7.0;
    bar(s);
}
fn f1(x: i32) -> void {
    var s: S = S { d: 0.0 };
    unsafe {
        var p: ptr c_char = (&s.d) as ptr c_char;
        p[1] = x as c_char;
    }
    s.d = s.d * 7.0;
    bar(s);
}
fn f2(x: i32) -> void {
    var s: S = S { d: 0.0 };
    unsafe {
        var p: ptr c_char = (&s.d) as ptr c_char;
        p[2] = x as c_char;
    }
    s.d = s.d * 7.0;
    bar(s);
}
fn f3(x: i32) -> void {
    var s: S = S { d: 0.0 };
    unsafe {
        var p: ptr c_char = (&s.d) as ptr c_char;
        p[3] = x as c_char;
    }
    s.d = s.d * 7.0;
    bar(s);
}
