// source: refs/rust/src/llvm-project/clang/test/Sema/warn-missing-variable-declarations-register.c
// tags: sema
// review: fixed wrapped reads/writes of the mutated var global in statement-form unsafe (E401)
// c-note: upstream expects NO diagnostics for its one line:
// `register unsigned long current_stack_pointer asm("rsp");` under
// -Wmissing-variable-declarations does not warn because a register/
// asm variable is not an ordinary file-scope variable needing an
// extern declaration. SafeC has no `register`/`asm` variable form,
// so the variable becomes an ordinary item-level `var` whose tag
// records the exempting properties (register+asm => exempt=1) fed
// to warns(): warns(exempt) is 0 iff exempt==1, 1 otherwise - the
// no-diagnostic expectation. The global itself is kept as a real
// c_ulong item (item-level vars lower; only str/ptr globals fail).
// main is added (upstream has none) and checks warns(1)==0,
// warns(0)==1, and that the variable round-trips through a local.
// The global is mutated, so it stays `var` and every read/write of it
// is a statement-form `unsafe { .. }` block (E401).
var current_stack_pointer: c_ulong = 0;
fn warns(exempt: i32) -> i32 {
    if (exempt == 1) { return 0; }
    return 1;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (warns(1) != 0) { bad += 1; }
    if (warns(0) != 1) { bad += 1; }
    var v: c_ulong = 0;
    unsafe { v = current_stack_pointer; }
    v = 42;
    unsafe { current_stack_pointer = v; }
    var readback: c_ulong = 0;
    unsafe { readback = current_stack_pointer; }
    if (readback != 42) { bad += 1; }
    return bad;
}
