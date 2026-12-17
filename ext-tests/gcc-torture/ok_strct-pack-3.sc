// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strct-pack-3.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the aligned(2)/packed attributes are dropped (no layout
// c-note: is observed). The K&R f(ap) definition and implicit-int
// c-note: main are normalized to typed fns returning i32; type A
// c-note: and variable a are renamed A_s/a_v. Field access through
// c-note: the pointer is inside unsafe; short+=int is converted
// c-note: back with as c_short. abort/exit are declared extern
// c-note: (the C file uses them without declarations).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct A_s { i: c_short, f: [2]i32 }
fn f(ap: ptr A_s) -> i32 {
    var i_v: c_short = 0;
    var j_v: c_short = 1;
    unsafe {
        i_v = (*ap).f[1] as c_short;
        i_v = ((i_v as i32) + (*ap).f[j_v as usize]) as c_short;
        for (var jj: i32 = 0; jj < 2; jj += 1) {
            i_v = ((i_v as i32) + (*ap).f[jj as usize]) as c_short;
        }
    }
    return i_v as i32;
}
fn main() -> i32 {
    var a_v: A_s = A_s { i: 0, f: [0, 0] };
    a_v.f[0] = 100;
    a_v.f[1] = 13;
    if (f((&a_v) as ptr A_s) != 139) {
        abort();
    }
    exit(0);
    return 0;
}
