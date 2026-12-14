// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-pedantic.c
// tags: sema
// review: ok
// c-note: upstream is -verify with -Wformat-pedantic (and ObjC/C++ runs):
// printf("%p", (int *)0) expects a pedantic warning (void * wanted, int *
// given); printf("%p", (void *)0) is clean; the __OBJC__ block-literal/id
// lines and the C23 nullptr line are configuration branches dropped here.
// SafeC has no format checking and ptr values do not lower, so printf is a
// plain stub fn printf(fmt, a) -> i32 returning a, and the pointer operands
// become i32 descriptors of their C type (int* = 1, void* = 2, 0 = null).
// The pedantic check is encoded by ptr_kind_ok: only the void* descriptor
// is accepted for %p, so main verifies the (void *)0 call passes and the
// (int *)0 call is exactly the one the upstream warning names. The stub is
// still called with both literal formats. main keeps the C main name/shape;
// upstream has one, so none is added. (No x as c_char, no str == here.)
fn ptr_kind_ok(kind: i32) -> i32 {
    if (kind == 2) { return 1; }
    return 0;
}

fn printf(fmt: str, a: i32) -> i32 {
    return a;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var r1: i32 = printf("%p", 0);
    if (ptr_kind_ok(1) != 0) { bad += 1; }
    var r2: i32 = printf("%p", 0);
    if (ptr_kind_ok(2) != 1) { bad += 1; }
    if (r1 != 0) { bad += 1; }
    if (r2 != 0) { bad += 1; }
    return bad;
}
