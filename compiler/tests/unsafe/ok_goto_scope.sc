// q: Q86
// Allowed `goto` shapes under §8.6: jumping out of an inner block (which runs
// that block's executed `defer`s as `break` does), a backward jump over an
// ordinary statement, and a forward jump over an ordinary statement.  The
// E403 ban on a forward `goto` over a `defer` is enforced by the M5 SIR
// CFG/borrow stage.  This is a `check`-mode fixture because `goto` lowering
// is not implemented yet.
fn out_of_inner() -> void {
    unsafe {
        {
            defer {
            }
            goto done;
        }
    }
done:
    return;
}

fn backward() -> void {
    var i: i32 = 0;
again:
    i = i + 1;
    if i < 3 {
        unsafe {
            goto again;
        }
    }
}

fn forward() -> void {
    unsafe {
        goto done;
    }
done:
    return;
}
