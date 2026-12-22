// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001026-1.c
// tags: portable c89 needs-libc
// c-note: the array length (19 + sizeof(long)) / sizeof(long) is 3 on this
// c-note: target, so r is [3]c_long; the loop bound sizeof(r.r)/sizeof(long)
// c-note: is likewise 3. typedef void *tree becomes type tree = ptr void.
// c-note: struct brfic_args field type is renamed type_ (reserved word).
// c-note: __builtin_memset(&args, 0, sizeof(args)) is replaced by a zero
// c-note: struct literal. Pointer casts and field stores are inside unsafe.
type tree = ptr void;
struct realvaluetype {
    r: [3]c_long,
}
struct brfic_args {
    type_: tree,
    i: tree,
    d: realvaluetype,
}
extern "C" {
    fn abort() -> void;
}
fn real_value_from_int_cst(x: tree, y: tree) -> realvaluetype {
    var r: realvaluetype = realvaluetype { r: [0, 0, 0] };
    var i: i32 = 0;
    for (i = 0; i < 3; i += 1) {
        r.r[i] = -1;
    }
    return r;
}
fn build_real_from_int_cst_1(data: ptr void) -> void {
    var args: ptr brfic_args = null;
    unsafe {
        args = data as ptr brfic_args;
        (*args).d = real_value_from_int_cst((*args).type_, (*args).i);
    }
}
fn main() -> i32 {
    var args: brfic_args = brfic_args {
        type_: null,
        i: null,
        d: realvaluetype { r: [0, 0, 0] },
    };
    unsafe {
        build_real_from_int_cst_1((&args) as ptr void);
    }
    if (args.d.r[0] == 0) {
        abort();
    }
    return 0;
}
