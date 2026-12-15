// dump: hir
// q: Q106
// A slot with only IndexMut, so `s[0] = 5` falls back to `*get_mut(^s, 0) = 5`.
struct Slot { x: i32 }
fn slot_has(self: ref(Slot), key: i32) -> bool { return key == 0; }
fn slot_get_mut(self: mut(Slot), key: i32) -> mut(i32) {
    var s: mut(Slot) = self;
    return ^s.x;
}
satisfy IndexMut(Slot, i32, i32) { const has = slot_has; const get_mut = slot_get_mut; }
fn write() -> void {
    var s = Slot { x: 0 };
    s[0] = 5;
}
