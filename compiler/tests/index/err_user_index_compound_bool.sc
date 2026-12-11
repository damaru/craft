// q: Q22
// `+=` on a bool element stays E300 through the desugared call-key form.
// expect: E300 line 11 col 5
struct Flag { v: bool }
fn flag_get(self: ref(Flag), k: i32) -> bool { return self.v; }
fn flag_set(self: mut(Flag), k: i32, v: bool) { self.v = v; }
satisfy Index(Flag, i32, bool) { const get = flag_get; }
satisfy IndexSet(Flag, i32, bool) { const set = flag_set; }
fn f() -> void {
    var b = Flag { v: true };
    b[next()] += true;
}
fn next() -> i32 { return 0; }
