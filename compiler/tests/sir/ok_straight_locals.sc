// dump: sir
// q: Q140
// Locals: const/var bindings, reassignment, and a call result materialised
// in a temporary local inside a statement temporary scope.
fn bump(x: i32) -> i32 {
    return x + 1;
}

fn locals(a: i32, b: i32) -> i32 {
    const base: i32 = a;
    var acc: i32 = b;
    acc = acc + base;
    const next: i32 = bump(acc) + 1;
    return next;
}
