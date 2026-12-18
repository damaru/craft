// lib_guards.sc -- test-local stand-ins for std/cell (spec/memory.md §2b,
// spec/lib/cell.md), declared once for the borrow conformance fixtures.
//
// Cell(T) and RefCell(T) are interior-mutable cells built with `unsafe` in
// the library; here only their signatures matter for type and borrow
// checking, so the bodies that would perform the unchecked store are traps.
// `Cell` and `RefCell` are never `Sync` (spec/concurrency.md §3), and the
// `Ref`/`RefMut` guards satisfy `Deref`/`DerefMut`/`Drop` (Q155).
//
// The compiler's M2 method table gives one method name per declaration
// scope, so the constructors and guard operations are free functions where
// a name repeats across `Cell` and `RefCell` or `Ref` and `RefMut`.

pub enum BorrowErr { SharedLive, ExclusiveLive }

pub struct Cell(T: type) where Copy(T) { v: T }

pub fn cell_new(T: type, v: T) -> Cell(T) { return Cell(T) { v: v }; }
pub fn Cell(T: type).get(self: ref(Cell(T))) -> T { return self.v; }
pub fn Cell(T: type).set(self: ref(Cell(T)), v: T) { unreachable(); }

pub struct RefCell(T: type) { v: T, state: isize }

pub fn refcell_new(T: type, v: T) -> RefCell(T) {
    return RefCell(T) { v: v, state: 0 };
}
pub struct Ref(a: lifetime, T: type) { cell: ref(a, RefCell(T)) }
pub struct RefMut(a: lifetime, T: type) { cell: ref(a, RefCell(T)) }

pub fn RefCell(T: type).borrow(a: lifetime, self: ref(a, RefCell(T))) -> Ref(a, T) {
    return unreachable();
}
pub fn RefCell(T: type).borrow_mut(a: lifetime, self: ref(a, RefCell(T))) -> RefMut(a, T) {
    return unreachable();
}

pub fn ref_deref(a: lifetime, T: type, b: lifetime, g: ref(b, Ref(a, T))) -> ref(b, T) {
    return unreachable();
}
pub fn refmut_deref(a: lifetime, T: type, b: lifetime, g: ref(b, RefMut(a, T))) -> ref(b, T) {
    return unreachable();
}
pub fn refmut_deref_mut(a: lifetime, T: type, b: lifetime, g: mut(b, RefMut(a, T))) -> mut(b, T) {
    return unreachable();
}
pub fn ref_drop(a: lifetime, T: type, g: mut(Ref(a, T))) -> void { return; }
pub fn refmut_drop(a: lifetime, T: type, g: mut(RefMut(a, T))) -> void { return; }

satisfy(a: lifetime, T: type) Deref(Ref(a, T), T) { const deref = ref_deref; }
satisfy(a: lifetime, T: type) Deref(RefMut(a, T), T) { const deref = refmut_deref; }
satisfy(a: lifetime, T: type) DerefMut(RefMut(a, T), T) { const deref_mut = refmut_deref_mut; }
satisfy(a: lifetime, T: type) Drop(Ref(a, T)) { const drop = ref_drop; }
satisfy(a: lifetime, T: type) Drop(RefMut(a, T)) { const drop = refmut_drop; }
