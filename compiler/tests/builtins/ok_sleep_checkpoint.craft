// q: Q125 Q142
fn f() -> void {
    const a: Result(void, Cancelled) = sleep(10);
    const b: Result(void, Cancelled) = checkpoint();
    drop(a);
    drop(b);
}
