// mode: run
// q: Q106
// M4b B24: a generic user type satisfies the `Index` and `IndexSet`
// requirements with a generic satisfaction (spec/generics.md §4).
struct Box(T: type) { a: T }

fn box_has(T: type, self: ref(Box(T)), k: i32) -> bool { return k == 0; }
fn box_get(T: type, self: ref(Box(T)), k: i32) -> T where Copy(T) { return self.a; }
fn box_set(T: type, self: mut(Box(T)), k: i32, v: T) { self.a = v; }

// A generic method on the head first: M2 resolve leaks the type parameter
// names of a generic method into the unit scope, and the satisfaction needs
// them (see the defect reported with B24).
fn Box(T: type).len(self: ref(Box(T))) -> usize { return 1; }

satisfy(T: type) Index(Box(T), i32, T) where Copy(T) { const has = box_has; const get = box_get; }
satisfy(T: type) IndexSet(Box(T), i32, T) { const set = box_set; }

fn main() -> i32 {
    return 0;
}
