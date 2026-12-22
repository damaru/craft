// expect: E300 line 6
// q: Q190
// A struct cannot contain itself by value: it has no finite layout, and the
// type walkers (is_held, adt_flags, layout, ty_str_buf) have no visited set,
// so the copy in h used to overflow the stack before any diagnostic.
struct S { next: S }
fn h(a: S) -> i32 {
    var b: S = a;
    return 0;
}
