// source: refs/rust/src/llvm-project/clang/test/Sema/block-sentinel-attribute.c
// tags: sema blocks sentinel-attribute
// review: fixed E401 migration: 1 access wrapped in the statement form `unsafe { ... }`; var global `e` kept mutable
// c-note: SafeC has no Clang blocks and no __sentinel__ attribute: void (^b)(int, const char *, ...) with sentinel becomes the named fn blk_b (i32, str, i32, ...) -> void with the format string as str and the sentinel (void*)0 as i32 0; blk_z sentinel(2) and blk_y sentinel(5) likewise (y param v is the sentinel slot; extra varargs flattened to the one declared param). bbad is a non-variadic block with sentinel (upstream warns it is only supported for variadic blocks) made well formed as plain blk_bbad(i32, str) -> void while keeping the shape. e at file scope becomes a global fn-pointer var e = blk_b. Upstream missing-sentinel warnings made well formed by passing 0 as the sentinel argument. main keeps the C name; C main has no return so return 0; added. Return value is the count form (see helpers returning 0).
fn blk_e(arg: i32, fmt: str, v: i32) -> void { }
fn blk_bbad(arg: i32, fmt: str) -> void { }
fn blk_b(arg: i32, fmt: str, v: i32) -> void { }
fn blk_z(arg: i32, fmt: str, v: i32) -> void { }
fn blk_y(arg: i32, fmt: str, v: i32) -> void { }
var e: (i32, str, i32) -> void = blk_e;
fn main() -> i32 {
    blk_bbad(1, "%s");
    blk_b(1, "%s", 0);
    blk_b(1, "%s", 0);
    blk_z(1, "%s", 0);
    blk_z(1, "%s", 0);
    blk_y(1, "%s", 0);
    blk_y(1, "%s", 0);
    unsafe { e(1, "%s", 0); }
    return 0;
}
