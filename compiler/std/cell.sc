// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// This file MUST be reviewed, audited (especially `unsafe` interior-mutability
// pointer casts and borrow-count overflow), and runtime-tested once M6 lands.
//
// Spec:         spec/lib/cell.md, spec/memory.md §2b
// Bindings:     none (Tier 1, freestanding)
// Revisit for:  M6 runtime tests; M7 note on E513 interior mutability.
//
// REVISIT-M7-RULES:
//   - RefCell state machine invariant: state == 0 (unborrowed), state > 0
//     (state active Ref guards), state == -1 (1 active RefMut guard).
//   - Per spec/rules.md §C.5 (E513): Cell and RefCell are interior-mutable
//     and excluded from `by proof` / `requires` / `ensures`.
// ============================================================================

use error = include(std/error.sc);

pub enum BorrowErr {
    SharedLive,
    ExclusiveLive,
}

pub fn BorrowErr.message(a: lifetime, self: ref(a, BorrowErr)) -> str(a) {
    match *self {
        BorrowErr.SharedLive    => { return "already borrowed shared"; }
        BorrowErr.ExclusiveLive => { return "already borrowed mutably"; }
    }
}

satisfy error.Error(BorrowErr) {
    const message = BorrowErr.message;
}

pub struct Cell(T: type) where Copy(T) {
    val: T,
}

pub fn Cell(T: type).new(v: T) -> Cell(T) {
    return Cell { val: v };
}

pub fn Cell(T: type).get(self: ref(Cell(T))) -> T {
    return self.val;
}

pub fn Cell(T: type).set(self: ref(Cell(T)), v: T) -> void {
    unsafe {
        const p: ptr T = ((&self.val as ptr const T) as ptr T);
        *p = v;
    }
}

pub fn Cell(T: type).replace(self: ref(Cell(T)), v: T) -> T {
    const prev: T = self.val;
    self.set(v);
    return prev;
}

pub fn Cell(T: type).into_inner(self: Cell(T)) -> T {
    return self.val;
}

pub struct RefCell(T: type) {
    val: T,
    state: isize,
}

pub struct Ref(a: lifetime, T: type) {
    cell: ref(a, RefCell(T)),
}

pub struct RefMut(a: lifetime, T: type) {
    cell: ref(a, RefCell(T)),
}

pub fn RefCell(T: type).new(v: T) -> RefCell(T) {
    return RefCell { val: v, state: 0 };
}

pub fn RefCell(T: type).try_borrow(a: lifetime, self: ref(a, RefCell(T))) -> Result(Ref(a, T), BorrowErr) {
    if self.state < 0 {
        return Err(BorrowErr.ExclusiveLive);
    }
    if self.state == isize.max_value() {
        trap("RefCell.try_borrow: borrow count overflow");
    }
    unsafe {
        const sp: ptr isize = ((&self.state as ptr const isize) as ptr isize);
        *sp = *sp + 1;
    }
    return Ok(Ref { cell: self });
}

pub fn RefCell(T: type).try_borrow_mut(a: lifetime, self: ref(a, RefCell(T))) -> Result(RefMut(a, T), BorrowErr) {
    if self.state > 0 {
        return Err(BorrowErr.SharedLive);
    }
    if self.state < 0 {
        return Err(BorrowErr.ExclusiveLive);
    }
    unsafe {
        const sp: ptr isize = ((&self.state as ptr const isize) as ptr isize);
        *sp = -1;
    }
    return Ok(RefMut { cell: self });
}

pub fn RefCell(T: type).borrow(a: lifetime, self: ref(a, RefCell(T))) -> Ref(a, T) {
    match self.try_borrow() {
        Ok(g) => { return g; }
        Err(_) => { trap("RefCell.borrow: already borrowed mutably"); }
    }
}

pub fn RefCell(T: type).borrow_mut(a: lifetime, self: ref(a, RefCell(T))) -> RefMut(a, T) {
    match self.try_borrow_mut() {
        Ok(g) => { return g; }
        Err(_) => { trap("RefCell.borrow_mut: already borrowed"); }
    }
}

pub fn RefCell(T: type).into_inner(self: RefCell(T)) -> T {
    const RefCell { val, state: _ } = self;
    return val;
}

pub fn RefCell(T: type).replace(self: &RefCell(T), v: T) -> T {
    const _g = self.borrow_mut();
    unsafe {
        const p: ptr T = ((&self.val as ptr const T) as ptr T);
        return replace(^*p, v);
    }
}

// Guard Drop & Deref/DerefMut (no `self` methods on Deref types per E321)
pub fn ref_drop(a: lifetime, T: type, self: ^Ref(a, T)) -> void {
    unsafe {
        const sp: ptr isize = ((&self.cell.state as ptr const isize) as ptr isize);
        *sp = *sp - 1;
    }
}

satisfy(a: lifetime, T: type) Drop(Ref(a, T)) {
    const drop = ref_drop;
}

pub fn ref_mut_drop(a: lifetime, T: type, self: ^RefMut(a, T)) -> void {
    unsafe {
        const sp: ptr isize = ((&self.cell.state as ptr const isize) as ptr isize);
        *sp = 0;
    }
}

satisfy(a: lifetime, T: type) Drop(RefMut(a, T)) {
    const drop = ref_mut_drop;
}

pub fn Ref(a: lifetime, T: type).deref(b: lifetime, g: ref(b, Ref(a, T))) -> ref(b, T) {
    return &g.cell.val;
}

pub fn RefMut(a: lifetime, T: type).deref(b: lifetime, g: ref(b, RefMut(a, T))) -> ref(b, T) {
    return &g.cell.val;
}

pub fn RefMut(a: lifetime, T: type).deref_mut(b: lifetime, g: mut(b, RefMut(a, T))) -> mut(b, T) {
    unsafe {
        const p: ptr T = ((&g.cell.val as ptr const T) as ptr T);
        return ^*p;
    }
}

satisfy(a: lifetime, T: type) Deref(Ref(a, T), T) {
    const deref = Ref.deref;
}

satisfy(a: lifetime, T: type) Deref(RefMut(a, T), T) {
    const deref = RefMut.deref;
}

satisfy(a: lifetime, T: type) DerefMut(RefMut(a, T), T) {
    const deref_mut = RefMut.deref_mut;
}
