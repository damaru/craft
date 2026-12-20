// mode: run
// q: Q122 Q83
// Writing through an owner is safe code, not an unsafe operation: §12.3's list
// of operations allowed in `unsafe` names raw pointers and never `own`, and
// §4.2 gives `own(T)` no `unsafe` requirement (unlike `ptr(T)`, which "may be
// declared and passed in safe code" but must be dereferenced in `unsafe`).
// §10.1 does require a mutable owner, because `const` on an `own(T)` binding
// is deep, and every write here has a `var` root, a `mut` borrow or a
// temporary place, so all of them are accepted without `unsafe`.
struct S { x: i32 }

fn param(var o: own(i32)) -> void {
    *o = 1;
    *o += 2;
}

fn param_struct(var o: own(S)) -> void {
    o.x = 1;
    (*o).x = 2;
}

fn local() -> i32 {
    var p: own(i32) = box(1);
    *p = 2;
    return *p;
}

fn local_array() -> void {
    var arr: own([3]i32) = box([1, 2, 3]);
    arr[0] = 9;
}

fn local_nested() -> void {
    var p: own(own(i32)) = box(box(1));
    **p = 2;
}

fn through_mut(o: mut(own(i32))) -> void {
    // An exclusive view is writable whatever holds the view.
    **o = 2;
}

fn main() -> i32 { return 0; }
