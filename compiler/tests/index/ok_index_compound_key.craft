// dump: hir
// q: Q106
// A call key is bound once as `kk` in an Index + IndexSet compound assignment;
// a plain local key keeps the cheaper compound-place form.
struct Box { x: i32 }
fn box_has(self: ref(Box), k: i32) -> bool { return k == 0; }
fn box_get(self: ref(Box), k: i32) -> i32 { return self.x + k; }
fn box_set(self: mut(Box), k: i32, v: i32) { self.x = v - k; }
satisfy Index(Box, i32, i32) { const has = box_has; const get = box_get; }
satisfy IndexSet(Box, i32, i32) { const set = box_set; }
fn next_key() -> i32 { return 1; }
fn bump() -> void {
    var b = Box { x: 0 };
    var i = 0;
    b[next_key()] += 1;
    b[i] += 2;
}
