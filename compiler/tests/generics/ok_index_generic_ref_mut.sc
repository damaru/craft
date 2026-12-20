// mode: run
// q: Q106
// M4b B24: a generic user type satisfies `IndexRef` and `IndexMut`.
struct Slot(T: type) { a: T }

fn slot_has(T: type, self: ref(Slot(T)), k: i32) -> bool { return k == 0; }
fn slot_get_ref(T: type, self: ref(Slot(T)), k: i32) -> ref(T) { return &self.a; }
fn slot_get_mut(T: type, self: mut(Slot(T)), k: i32) -> mut(T) {
    var s: mut(Slot(T)) = self;
    return ^s.a;
}

fn Slot(T: type).len(self: ref(Slot(T))) -> usize { return 1; }

satisfy(T: type) IndexRef(Slot(T), i32, T) { const has = slot_has; const get_ref = slot_get_ref; }
satisfy(T: type) IndexMut(Slot(T), i32, T) { const has = slot_has; const get_mut = slot_get_mut; }

fn main() -> i32 {
    return 0;
}
