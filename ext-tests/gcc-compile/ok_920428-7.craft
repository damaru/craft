// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920428-7.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 line dropped. The undeclared f is an extern
// c-note: "C" declaration. The parameter x (same name as the function)
// c-note: is renamed xp. a[i++] is sequenced as read then increment.
extern "C" {
    fn f(p: f32) -> void;
}
fn x(xp: ptr f32) -> i32 {
    var a: [4]i32 = [0, ..];
    var i: i32 = 0;
    for (var j: i32 = 0; j < 2; j += 1) {
        var v1: i32 = a[i as usize];
        i += 1;
        f(v1 as f32);
        var v2: i32 = a[i as usize];
        i += 1;
        f(v2 as f32);
    }
    return 0;
}
