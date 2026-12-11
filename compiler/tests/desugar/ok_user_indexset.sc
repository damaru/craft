// dump: hir
// q: Q106
// A type satisfying IndexSet writes through an `IndexSet.set` reqcall.
struct Box { x: i32 }

fn box_set(self: mut(Box), k: i32, v: i32) { self.x = v + k; }

satisfy IndexSet(Box, i32, i32) { const set = box_set; }

fn write() -> void {
    var b = Box { x: 0 };
    b[0] = 5;
}
