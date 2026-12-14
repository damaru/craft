// source: refs/rust/src/llvm-project/clang/test/C/C23/n2549.c
// tags: conformance c23
// review: fixed i2549 is only read, so it became an item const (E401)
// c-note: upstream is -verify for N2549 binary literals: the whole test is
// `int i = 0b01;` (clean in C23; pedantic/compat warnings pre-C23 for the
// binary-literal extension). SafeC has no 0b prefix, so 0b01 folds to its
// decimal value 1 as an item-level var (keeping the global `i` shape, sized
// with a 2412-style suffix-free name i2549 to avoid collisions). main is
// added (C test has none) and checks i2549 == 1.
const i2549: i32 = 1;

fn main() -> i32 {
    var bad: i32 = 0;
    if (i2549 != 1) { bad += 1; }
    return bad;
}
