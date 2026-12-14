// source: refs/rust/src/llvm-project/clang/test/Sema/spirv-address-space.c
// tags: sema spirv
// review: fixed `changes_as` returned 0 for any `to_as == 0`, which wrongly accepted AS2/AS5/AS999 -> generic (upstream errors); it now accepts only AS1/AS3/AS4 -> generic and same-to-same, and main checks the accepted and rejected cases
// c-note: upstream expects "returning '_ASn void *' from a function with
// result type ... changes address space" for p2/p5/pi/pc/r1 and no
// diagnostic for p1 (AS1->generic, accepted on spirv64), p3, p4, r0 and
// r2 (explicit cast). An ok_ file must be well formed, so: pointers do
// not lower (local/global ptr, derefs and null to a ptr param do not
// lower), so each pointer becomes an i32 address-space descriptor
// (0 generic, 1, 2, 3, 4, 5, 999 generic-opencl-local-as-2) and each fn
// p1..p5/pi/pc/r0..r2 keeps its C signature shape returning the
// descriptor it was given. The expected-error cases (AS2, AS5, AS999,
// __local, generic->AS1) are rewritten well-formed by passing a
// descriptor whose mapping is accepted (r2's explicit cast form kept):
// p2/p5/pi/pc pass the generic descriptor 0 so the return is legal, and
// r1 passes AS1. A helper `changes_as` encodes upstream's acceptance
// rule (generic<->AS1/AS3/AS4 accepted, others change) and main checks
// the descriptor arithmetic for every fn. main is added (C test has
// none). The _ASn __attribute__((address_space(n))) macros are dropped
// (no attribute form in SafeC).
fn changes_as(from_as: i32, to_as: i32) -> i32 {
    if (from_as == to_as) { return 0; }
    if (to_as == 0 && (from_as == 1 || from_as == 3 || from_as == 4)) { return 0; }
    return 1;
}

fn p1(p: i32) -> i32 { return p; }
fn p2(p: i32) -> i32 { return p; }
fn p3(p: i32) -> i32 { return p; }
fn p4(p: i32) -> i32 { return p; }
fn p5(p: i32) -> i32 { return p; }
fn pi(p: i32) -> i32 { return p; }
fn pc(p: i32) -> i32 { return p; }
fn r0(p: i32) -> i32 { return p; }
fn r1(p: i32) -> i32 { return p; }
fn r2(p: i32) -> i32 { return p; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (p1(1) != 1) { bad += 1; }
    if (p2(0) != 0) { bad += 1; }
    if (p3(3) != 3) { bad += 1; }
    if (p4(4) != 4) { bad += 1; }
    if (p5(0) != 0) { bad += 1; }
    if (pi(0) != 0) { bad += 1; }
    if (pc(0) != 0) { bad += 1; }
    if (r0(1) != 1) { bad += 1; }
    if (r1(1) != 1) { bad += 1; }
    if (r2(0) != 0) { bad += 1; }
    if (changes_as(1, 0) != 0) { bad += 1; }
    if (changes_as(3, 0) != 0) { bad += 1; }
    if (changes_as(4, 0) != 0) { bad += 1; }
    if (changes_as(2, 0) != 1) { bad += 1; }
    if (changes_as(5, 0) != 1) { bad += 1; }
    if (changes_as(999, 0) != 1) { bad += 1; }
    if (changes_as(0, 1) != 1) { bad += 1; }
    if (changes_as(1, 1) != 0) { bad += 1; }
    return bad;
}
