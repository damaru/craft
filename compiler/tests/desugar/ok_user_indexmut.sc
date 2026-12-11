// dump: hir
// q: Q106
// A type satisfying only IndexMut writes through the
// `deref (reqcall IndexMut.get_mut ...)` place.
struct Slot { x: i32 }

satisfy IndexMut(Slot, i32, i32) { }

fn write() -> void {
    var s = Slot { x: 0 };
    s[0] = 5;
}
