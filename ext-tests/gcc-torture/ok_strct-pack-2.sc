// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strct-pack-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the aligned(2)/packed attributes are dropped (no layout
// c-note: is observed; the packed pointer field is stored and the
// c-note: program exits). Type A and variable a are renamed A_s
// c-note: and a_v; the ap->ap[j] store is inside unsafe.
extern "C" {
    fn exit(status: c_int) -> void;
}
struct A_s { a: c_short, ap: [2]ptr c_short }
fn main() -> i32 {
    var i_v: c_short = 0;
    var j_v: c_short = 1;
    var a_v: A_s = A_s { a: 0, ap: [null, null] };
    var ap: ptr A_s = null;
    unsafe {
        ap = (&a_v) as ptr A_s;
        (*ap).ap[j_v as usize] = (&i_v) as ptr c_short;
    }
    exit(0);
    return 0;
}
