// dump: sir
// q: Q81 Q106
// Assignment evaluates the subexpressions of the place first, then the right-
// hand side, then the place-forming call and the store (language §7.5).
struct Box { x: i32 }

fn box_has(self: ref(Box), k: i32) -> bool {
    return k == 0;
}

fn box_get(self: ref(Box), k: i32) -> i32 {
    return self.x + k;
}

fn box_set(self: mut(Box), k: i32, v: i32) {
    self.x = v - k;
}

satisfy Index(Box, i32, i32) { const has = box_has; const get = box_get; }
satisfy IndexSet(Box, i32, i32) { const set = box_set; }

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

fn key() -> i32 {
    return 1;
}

fn val() -> i32 {
    return 4;
}

fn set_call_key() -> i32 {
    var b: Box = Box { x: 0 };
    b[key()] = val();
    return b[1];
}

fn set_array_key() -> i32 {
    var a: [3]i32 = [1, 2, ..];
    a[key()] = val();
    var i: i32 = 1;
    return a[i];
}

fn set_deferred_place() -> i32 {
    var s: Slot = Slot { x: 1 };
    s[0] = s.len();
    return s[0];
}

fn main() -> i32 {
    return set_call_key() + set_array_key() + set_deferred_place();
}
