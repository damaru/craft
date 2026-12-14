// source: refs/rust/src/llvm-project/clang/test/Sema/attr-target-version-unsupported.c
// tags: sema
// review: ok
// c-note: Upstream (-triple x86_64-unknown-unknown, -fsyntax-only -verify)
// expects only "unknown attribute 'target_version' ignored" warning on
// x86 (target_version is an aarch64 attribute): the function is otherwise
// well formed. SafeC has no target_version attribute, so it is dropped,
// foo becomes a plain stub, and the warn-and-ignore is encoded as
// tv_class(kind) -> 0 ok, 1 warn-and-ignore, where kind is 0 plain
// function, 1 target_version on a target that ignores it. main added
// (upstream is -fsyntax-only, no main).
fn tv_class(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    return 0;
}

fn foo() -> i32 { return 3; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (tv_class(0) != 0) { bad += 1; }
    if (tv_class(1) != 1) { bad += 1; }
    if (foo() != 3) { bad += 1; }
    return bad;
}
