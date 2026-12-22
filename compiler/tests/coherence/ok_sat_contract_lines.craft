// A `requires by` line is legal for the requirement's one operation that
// carries a `requires` clause.
requirement Checked(T: type) {
    fn has(self: ref(T), k: i32) -> bool;
    fn get(self: ref(T), k: i32) -> i32 requires(has(self, k));
}

struct Map { x: i32 }

fn map_has(self: ref(Map), k: i32) -> bool { return true; }
fn map_get(self: ref(Map), k: i32) -> i32 { return self.x; }

satisfy Checked(Map) {
    const has = map_has;
    const get = map_get;
    requires by assume("caller checked");
}
