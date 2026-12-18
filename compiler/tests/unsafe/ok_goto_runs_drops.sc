// dump: drops
// q: Q86 Q75 Q79
// Spec §8.6/Q86: a `goto` that leaves an inner block runs that block's owner drop
// and its executed `defer` before jumping to the enclosing label.
fn leave() -> void {
    unsafe {
        {
            const x: own(i32) = box(1);
            defer {
            }
            goto done;
        }
    }
done:
    return;
}
