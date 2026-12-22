// Imported unit for ok_cross_unit_generic: generic struct + methods, a
// generic free function with `where Copy(T)` and an `Option(T)` result, and
// a non-generic helper that calls the generic methods itself.

pub struct Bag(T: type) {
    n: i32,
    v: T,
}

pub fn Bag(T: type).new(v: T) -> Bag(T) {
    return Bag(T) { n: 0, v: v };
}

pub fn Bag(T: type).bump(self: mut(Bag(T)), by: i32) -> void {
    self.n = self.n + by;
}

pub fn Bag(T: type).read(self: ref(Bag(T))) -> i32 {
    return self.n;
}

pub fn Bag(T: type).value(self: ref(Bag(T))) -> T where Copy(T) {
    return self.v;
}

pub fn wrap(T: type, v: T) -> Option(T) where Copy(T) {
    return Some(v);
}

pub fn unwrap_or(T: type, o: Option(T), fallback: T) -> T where Copy(T) {
    match o {
        Some(v) => { return v; }
        None => { return fallback; }
    }
}

pub fn internal_use() -> i32 {
    var b: Bag(i32) = Bag(i32).new(1);
    b.bump(2);
    b.bump(3);
    return b.read() + b.value();
}
