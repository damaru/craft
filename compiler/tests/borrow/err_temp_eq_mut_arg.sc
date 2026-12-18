// q: Q140
// expect: E001 line 20
// Q140/§7.5: `x == f(^x)` lowers to `equals(&x, &f(^x))`; operands are
// evaluated left to right, so `f(^x)` forms an active Mut loan on `x` and the
// shared borrow `&x` of the left operand conflicts with it (E001). The
// right-hand side of `==` is evaluated before the borrows for the call.
struct S { x: i32 }

fn S.equals(a: ref(S), b: ref(S)) -> bool { return a.x == b.x; }

satisfy PartialEq(S) { const equals = S.equals; }

fn f(x: mut(S)) -> S {
    x.x = x.x + 1;
    return S { x: x.x };
}

fn bad() -> bool {
    var x: S = S { x: 1 };
    const r: bool = x == f(^x);
    return r;
}

fn main() -> i32 { return 0; }
