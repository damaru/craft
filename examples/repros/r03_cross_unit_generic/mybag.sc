// mybag.sc — imported module for the cross-unit generic repro (see imp_main.sc).
//
// A generic struct with generic methods, plus a NON-generic helper whose body
// calls those generic methods. None of it is reachable from the same unit as
// the caller; everything is reached through `include("mybag.sc")`.

pub struct Bag(T: type) { n: i32 }

pub fn Bag(T: type).new() -> Bag(T) { return Bag(T) { n: 0 }; }

pub fn Bag(T: type).bump(self: mut(Bag(T)), v: T) -> void { self.n = self.n + 0; }

pub fn Bag(T: type).read(self: ref(Bag(T))) -> i32 { return self.n; }

// Non-generic function in the SAME imported module that calls the generic
// methods above. If cross-unit generic lowering worked, this would build.
pub fn internal_use() -> i32 {
    var b: Bag(i32) = Bag(i32).new();
    b.bump(1);
    b.bump(2);
    return b.read();
}