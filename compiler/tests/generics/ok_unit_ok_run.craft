// mode: run
// exit: 0
// q: Q126 Q205
// Unit handling: `()` is the empty value of type `void` (and `Result((), ())`
// names Result(void, void)); a void payload accepts `Ok(())` like `Ok()`, and
// a void function may `return ();`.
fn ok_empty() -> Result(void, void) {
    return Ok(());
}

fn ok_typed() -> Result((), ()) {
    return Ok(());
}

fn unit_ret() -> void {
    return ();
}

fn main() -> i32 {
    const a: Result(void, void) = ok_empty();
    const b: Result((), ()) = ok_typed();
    const c: Result(void, void) = b;
    unit_ret();
    match a {
        Ok(_) => { }
        Err(_) => { return 1; }
    }
    match c {
        Ok() => { }
        Err() => { return 2; }
    }
    return 0;
}
