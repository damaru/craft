// q: Q154
// The bound function's signature is compared region-erased: elided lifetimes
// on both sides match.
requirement Lookup(T: type) {
    fn find(self: ref(T), k: i32) -> ref(i32);
}

struct Map { x: i32 }

fn map_find(self: ref(Map), k: i32) -> ref(i32) { return &self.x; }

satisfy Lookup(Map) { const find = map_find; }
