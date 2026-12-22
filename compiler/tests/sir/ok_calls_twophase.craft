// dump: sir
// q: Q81 Q106
// The receiver adjustment of a `self: mut` method and the `^x` of an
// indexing desugaring are reserved as shared borrows, then activated at the
// call that uses them (language §7.5, Q81).
struct S { x: i32 }

fn S.bump(self: ^S, d: i32) -> void {
    self.x = self.x + d;
}

fn S.get(self: &S) -> i32 {
    return self.x;
}

struct Slot { x: i32 }

fn slot_has(self: ref(Slot), k: i32) -> bool {
    return k == 0;
}

fn slot_get(self: ref(Slot), k: i32) -> i32 {
    return self.x;
}

fn slot_get_mut(self: mut(Slot), k: i32) -> mut(i32) {
    var s: mut(Slot) = self;
    return ^s.x;
}

fn Slot.len(self: ref(Slot)) -> i32 {
    return 1;
}

satisfy Index(Slot, i32, i32) { const has = slot_has; const get = slot_get; }
satisfy IndexMut(Slot, i32, i32) { const has = slot_has; const get_mut = slot_get_mut; }

fn recv_twophase() -> i32 {
    var s: S = S { x: 1 };
    s.bump(s.get());
    return s.x;
}

fn index_twophase() -> i32 {
    var s: Slot = Slot { x: 1 };
    s[0] = s.len();
    return s[0];
}

fn main() -> i32 {
    return recv_twophase() + index_twophase();
}
