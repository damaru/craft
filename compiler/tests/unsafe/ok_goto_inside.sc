// q: Q86
// The accept side of E403: inside `unsafe` a `goto` to a label of the same
// block is accepted, and the labelled statement is accepted outside one.
// This is a `check`-mode fixture: `goto` lowering is not implemented yet, so
// a build of the same source stops later with E600-slice ("a statement that is
// not lowerable yet"), which is a separate gap from the safety gate.
fn a() -> void {
    unsafe {
        goto done;
    done:
        return;
    }
}
fn b() -> void {
    unsafe { goto done; }
done:
    return;
}
