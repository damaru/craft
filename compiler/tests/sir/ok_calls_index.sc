// dump: sir
// q: Q106 Q81
// User index places desugar to requirement calls: `b[k]` reads through
// `Index.get`, `&b[k]` through `IndexRef.get_ref`, and `b[k] = v` through
// `IndexSet.set` with the receiver borrow reserved before the key and value
// and activated at the call.
struct Box { x: i32 }

fn box_has(self: ref(Box), k: i32) -> bool {
    return k == 0;
}

fn box_get(self: ref(Box), k: i32) -> i32 {
    return self.x + k;
}

fn box_get_ref(self: ref(Box), k: i32) -> ref(i32) {
    return &self.x;
}

fn box_set(self: mut(Box), k: i32, v: i32) {
    self.x = v - k;
}

satisfy Index(Box, i32, i32) { const has = box_has; const get = box_get; }
satisfy IndexRef(Box, i32, i32) { const has = box_has; const get_ref = box_get_ref; }
satisfy IndexSet(Box, i32, i32) { const set = box_set; }

fn key() -> i32 {
    return 1;
}

fn val() -> i32 {
    return 4;
}

fn read_local() -> i32 {
    var b: Box = Box { x: 5 };
    const r: ref(i32) = &b[0];
    return *r + b[1];
}

fn write_local() -> i32 {
    var b: Box = Box { x: 0 };
    b[key()] = val();
    return b[1];
}

fn main() -> i32 {
    return read_local() + write_local();
}
