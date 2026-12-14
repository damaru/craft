// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3605_2.c
// tags: conformance c2y c23
// review: ok
// c-note: upstream expects one error: static_assert(1, _Generic(1,
// default: "Error Message")) - the diagnostic message must be a
// string literal, not a _Generic selection. SafeC has no
// _Static_assert at all and no _Generic in that position, so the
// ok_ file is made well formed keeping the shape: the assertion
// condition 1 becomes an i32 local cond3605_2 and the message
// expression becomes the literal str "Error Message" it selects to
// (str has no == or length, checked by first element 'E'=69). main
// is added (upstream C has none).
fn main() -> i32 {
    var bad: i32 = 0;
    var cond3605_2: i32 = 1;
    var msg: str = "Error Message";
    if (cond3605_2 != 1) { bad += 1; }
    if (msg[0] != 69) { bad += 1; }
    return bad;
}
