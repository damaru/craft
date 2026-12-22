// expect: E505 line 12
// q: Q136
// ISS-682: `Plain(T)` excludes a type that needs a drop (a `Drop`
// satisfaction), because such a type owns a resource.  The bound on `Hold`
// is checked at its application, E505 naming `Plain(D)`.
struct D { x: i32 }

fn d_drop(self: mut(D)) { }
satisfy Drop(D) { const drop = d_drop; }

struct Hold(T: type) where Plain(T) { v: T }
struct Bad { h: Hold(D) }

fn main() -> i32 {
    return 0;
}
