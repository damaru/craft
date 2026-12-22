// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr24135.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the nested function y and its __label__ gotos are rewritten
// c-note: inline: y only branches to xlab, which returns a + 2, so the
// c-note: switch on b becomes a match that falls through to that
// c-note: return. The xlab2 block after the return is unreachable in C
// c-note: and is dropped. The trampolines requirement no longer applies.
extern "C" {
    fn abort() -> void;
}
fn x(a: i32, b: i32) -> i32 {
    var aa: i32 = a + 2;
    match (b) {
        1 | 2 => {}
        _ => {}
    }
    return aa;
}
fn main() -> i32 {
    for (var j: i32 = 1; j <= 2; j += 1) {
        for (var i: i32 = 1; i <= 2; i += 1) {
            var a: i32 = x(j, i);
            if (a != 2 + j) {
                abort();
            }
        }
    }
    return 0;
}
