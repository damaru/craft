// mode: run
// exit: 6
// q: Q152 Q167
// SY-C1: the argument list of `$f($args)` has one template element, so the
// destination was sized for one element, but the splice writes as many as the
// rest parameter received.  Three arguments overflow it by one pointer (the
// one-slot allocation rounds to 16 bytes, i.e. two slots) and corrupt the AST
// allocated after it: before the fix this file aborted under UBSan with
// "member access within misaligned address ... for type 'const struct Node'".
// Two arguments fit, which is why g_list_splice_args passed either way.
fn add3(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }

comptime fn call(f: token, args: ...expr) -> token {
    return quote { $f($args) };
}

fn main() -> i32 {
    return call(add3, 1, 2, 3);
}
