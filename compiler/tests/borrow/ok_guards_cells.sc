// q: Q155 Q122
// §10.4/memory.md §2b: `Cell(T)` hands out copies through a shared borrow
// (its set/get take `self: ref(Cell(T))`), so safe code mutates it through a
// shared reference; `RefCell(T)` lends a `Ref` guard that satisfies `Deref`
// and `Drop`, and the guard's derived shared borrow is read through `&g`.
include("lib_guards.sc");

fn cell_through_shared() -> i32 {
    var c: Cell(i32) = cell_new(i32, 1);
    const r: ref(Cell(i32)) = &c;
    r.set(2);
    return r.get();
}

fn refcell_guard() -> i32 {
    var c: RefCell(i32) = refcell_new(i32, 7);
    const g: Ref(_, i32) = c.borrow();
    const r: ref(i32) = &g;
    return *r;
}

fn main() -> i32 { return cell_through_shared() + refcell_guard(); }
