// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-int.c
// tags: sema c89 c99
// review: fixed mutated global y stays var with statement-form unsafe read/write
// c-note: upstream expects "type specifier missing, defaults to int"
// diagnostics (warning in c89, ext-error in c99, error in c2x) for implicit
// int in foo/y/f/(x)/K&R `n` and a bitfield. SafeC has no implicit int, so
// as an ok_ file each site is written well formed with the defaulted int
// spelled out (foo/y/f's parameter/`i` in PAD become i32; the K&R parameter
// `n` becomes a typed i32 parameter, keeping the shape). The packed
// bitfield struct has no equivalent (bitfields are not in this subset), so
// `struct fooS` (renamed: SafeC has one namespace, the fn foo and the struct
// would collide) keeps only the field name with an i32 type. The NROW/tt
// macro body is dropped: SafeC macros here are plain fns and the expansion
// was inside the dropped ILPAD. main is added (the C test has none).
fn foo() -> i32 {
    return 0;
}

var y: i32 = 0;

fn f(x: i32) -> void {
    var keep: i32 = x;
    keep = x;
    return;
}

fn h19_insline(n: i32) -> void {
    var i: i32 = 0;
    i = n;
    return;
}

struct fooS { x: i32 }

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 0) { bad += 1; }
    unsafe {
        y = 3;
        if (y != 3) { bad += 1; }
    }
    f(7);
    h19_insline(9);
    var fld: fooS = fooS { x: 4 };
    if (fld.x != 4) { bad += 1; }
    return bad;
}
