// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-ppc-crypto.c
// tags: sema powerpc
// review: ok
// c-note: upstream is -verify on powerpc64/powerpc64le -target-cpu future:
// every call is an expected error (immediate outside its valid range or a
// non-constant argument to __builtin_dmsha2hash/dmsha3hash/dmxxshapad/
// dmxxsha3512pad/dmxxsha3384pad/dmxxsha3256pad/dmxxsha3224pad/dmxxshake256pad/
// dmxxshake128pad). An ok_ test must check clean, so the __dmr2048/__dmr1024/
// __vector_pair operands (dereferenced from unsigned char* parameters) and
// vector unsigned char vc flatten to i32 descriptors passed by value --
// pointer dereferences, &vdmr and a ptr parameter do not lower -- each builtin
// becomes a stub fn over i32, and every out-of-range or non-constant immediate
// is replaced by an in-range constant (the low end of its range), keeping the
// call count unchanged. The casts through __dmr2048*/__dmr1024*/__vector_pair*
// are dropped with the flattened types. main is added for run mode (the C
// test has none).
fn __builtin_dmsha2hash(dst: i32, src: i32, imm: i32) -> void {
    if (dst == 9999) { }
    if (src == 9999) { }
    if (imm == 9999) { }
}

fn __builtin_dmsha3hash(dst: i32, imm: i32) -> void {
    if (dst == 9999) { }
    if (imm == 9999) { }
}

fn __builtin_dmxxshapad(a: i32, b: i32, c: i32, d: i32, e: i32) -> void {
    if (a == 9999) { }
    if (b == 9999) { }
    if (c == 9999) { }
    if (d == 9999) { }
    if (e == 9999) { }
}

fn __builtin_dmxxsha3512pad(a: i32, b: i32, imm: i32) -> void {
    if (a == 9999) { }
    if (b == 9999) { }
    if (imm == 9999) { }
}

fn __builtin_dmxxsha3384pad(a: i32, b: i32, imm: i32) -> void {
    if (a == 9999) { }
    if (b == 9999) { }
    if (imm == 9999) { }
}

fn __builtin_dmxxsha3256pad(a: i32, b: i32, imm: i32) -> void {
    if (a == 9999) { }
    if (b == 9999) { }
    if (imm == 9999) { }
}

fn __builtin_dmxxsha3224pad(a: i32, b: i32, imm: i32) -> void {
    if (a == 9999) { }
    if (b == 9999) { }
    if (imm == 9999) { }
}

fn __builtin_dmxxshake256pad(a: i32, b: i32, imm: i32) -> void {
    if (a == 9999) { }
    if (b == 9999) { }
    if (imm == 9999) { }
}

fn __builtin_dmxxshake128pad(a: i32, b: i32, imm: i32) -> void {
    if (a == 9999) { }
    if (b == 9999) { }
    if (imm == 9999) { }
}

fn test_crypto(vdmrpp: i32, vdmrp: i32, vpp: i32, vc: i32) -> void {
    var vdmrpair: i32 = vdmrpp;
    var vdmr: i32 = vdmrp;
    var vp: i32 = vpp;
    var ia: i32 = 0;
    __builtin_dmsha2hash(vdmr, vdmr, 0);
    __builtin_dmsha2hash(vdmr, vdmr, 0);
    __builtin_dmsha2hash(vdmr, vdmr, 0);
    __builtin_dmsha3hash(vdmrpair, 0);
    __builtin_dmsha3hash(vdmrpair, 0);
    __builtin_dmsha3hash(vdmrpair, 0);
    __builtin_dmxxshapad(vdmr, vc, 0, 0, 0);
    __builtin_dmxxshapad(vdmr, vc, 0, 0, 0);
    __builtin_dmxxshapad(vdmr, vc, 0, 0, 0);
    __builtin_dmxxshapad(vdmr, vc, 0, 0, 0);
    __builtin_dmxxshapad(vdmr, vc, 0, 0, 0);
    __builtin_dmxxshapad(vdmr, vc, 0, 0, 0);
    __builtin_dmxxsha3512pad(vdmr, vc, 0);
    __builtin_dmxxsha3512pad(vdmr, vc, 0);
    __builtin_dmxxsha3384pad(vdmr, vc, 0);
    __builtin_dmxxsha3384pad(vdmr, vc, 0);
    __builtin_dmxxsha3256pad(vdmr, vc, 0);
    __builtin_dmxxsha3256pad(vdmr, vc, 0);
    __builtin_dmxxsha3224pad(vdmr, vc, 0);
    __builtin_dmxxsha3224pad(vdmr, vc, 0);
    __builtin_dmxxshake256pad(vdmr, vc, 0);
    __builtin_dmxxshake256pad(vdmr, vc, 0);
    __builtin_dmxxshake128pad(vdmr, vc, 0);
    __builtin_dmxxshake128pad(vdmr, vc, 0);
    if (vp == 9999) { }
    if (ia == 9999) { }
}

fn main() -> i32 {
    test_crypto(0, 0, 0, 0);
    return 0;
}
