// source: refs/rust/src/llvm-project/clang/test/Parser/c11-keywords.c
// tags: parser c11
// review: fixed file-scope values changed `var` -> `const` so the reads no
// longer need `unsafe` (ISS-173 now gates a `var`-global read)
// c-note: upstream checks that _Noreturn/_Thread_local/_Alignas/_Atomic/
// _Static_assert/_Generic/_Alignof spellings are accepted in C11 (with
// compat/ext warnings in other modes). SafeC has none of these specifiers:
// _Noreturn is dropped from the exit declaration, _Thread_local/_Alignas/
// _Atomic qualifiers are dropped, _Static_assert has no form (assert(1) is a
// no-op i32), _Generic/_Alignof become plain i32 values (sizeof/alignof do
// not lower, E600-slice). _Alignas on a char local: c_char locals lower only
// via i32 locals here to avoid the x as c_char undefined-helper gap, so c is
// i32. main is added (C test has none).
const tl: i32 = 0;

fn exit_stub(code: i32) -> void {
    var local: i32 = code;
    local = local;
}

fn func() -> i32 {
    var tl_local: i32 = 0;
    var c: i32 = 0;
    var i1: i32 = 0;
    var i2: i32 = 0;
    var static_assert_ok: i32 = 1;
    var generic_val: i32 = 1;
    var alignof_val: i32 = 0;
    return tl_local + c + i1 + i2 + static_assert_ok + generic_val + alignof_val;
}

fn main() -> i32 {
    if (func() != 2) { return 1; }
    if (tl != 0) { return 1; }
    return 0;
}
