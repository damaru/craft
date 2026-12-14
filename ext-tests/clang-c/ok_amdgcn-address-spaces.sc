// source: refs/rust/src/llvm-project/clang/test/Sema/amdgcn-address-spaces.c
// tags: sema amdgcn
// review: ok
// c-note: upstream checks which address-space-qualified pointer returns are
// accepted on amdgcn; the _AS2, _AS999 and opencl_local returns and the
// widening r1 return are errors. SafeC has no address spaces (and a local or
// global `ptr` does not lower), so every pointer is an i32 handle. With the
// address-space distinction gone, p1..pi, pc, r0..r2 all simply return their
// argument and the upstream errors become well-formed returns. main is added
// for run mode.
fn p1(p: i32) -> i32 {
    return p;
}

fn p2(p: i32) -> i32 {
    return p;
}

fn p3(p: i32) -> i32 {
    return p;
}

fn p4(p: i32) -> i32 {
    return p;
}

fn p5(p: i32) -> i32 {
    return p;
}

fn pi(p: i32) -> i32 {
    return p;
}

fn pc(p: i32) -> i32 {
    return p;
}

fn r0(p: i32) -> i32 {
    return p;
}

fn r1(p: i32) -> i32 {
    return p;
}

fn r2(p: i32) -> i32 {
    return p;
}

fn main() -> i32 {
    var x: i32 = 3;
    return p1(x) + p2(x) + p3(x) + p4(x) + p5(x) + pi(x) + pc(x)
        + r0(x) + r1(x) + r2(x) - 30;
}
