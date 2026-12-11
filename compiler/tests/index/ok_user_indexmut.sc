// dump: hir
// q: Q106
// A slot with only IndexMut, so `s[0] = 5` falls back to `*get_mut(^s, 0) = 5`.
struct Slot { x: i32 }
satisfy IndexMut(Slot, i32, i32) { }
fn write() -> void {
    var s = Slot { x: 0 };
    s[0] = 5;
}
