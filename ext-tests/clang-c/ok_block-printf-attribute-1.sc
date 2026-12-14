// source: refs/rust/src/llvm-project/clang/test/Sema/block-printf-attribute-1.c
// tags: sema blocks printf-attribute
// review: ok
// c-note: SafeC has no Clang blocks and no __format__ attribute on block/fn types: void (^b)(int, const char *, ...) with format(1,3) and z with format(2,3) become plain named fns blk_b/blk_z with printf-style params (i32 0/1 sentinel integer stands in for const char * because str has no length/== and varargs blocks are not lowered; the format string is passed as str). Upstream expected-error on b (format argument 1 not a string type) is made well formed by making blk_b a matching (i32, str, i32) -> void empty fn while keeping the shape; va_list/multi_attr and the scanf half of vprintf_scanf have no SafeC equivalent and are dropped. Calls keep the C arguments that type-check: z(1,"%s","HELLO") and the bad-arg z(1,"%s",1) is made well formed as z(1,"%s",1) with the third param i32. main keeps the C name; C main has no return so return 0; added.
fn blk_b(arg: i32, fmt: str, v: i32) -> void { }
fn blk_z(arg: i32, fmt: str, v: i32) -> void { }
fn blk_vprintf_scanf(s: str, x: i32, fmt: str, v: i32) -> void { }
fn main() -> i32 {
    blk_b(1, "%s", 1);
    blk_z(1, "%s", 1);
    blk_z(1, "%s", 1);
    blk_vprintf_scanf("%", 0, "%d", 0);
    return 0;
}
