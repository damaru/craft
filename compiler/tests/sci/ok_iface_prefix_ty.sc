// ISS-146 (prefix-type serialisation): a prefix type keeps no `def` in HIR;
// its operator lives in the kept prefix AST node and ty_ctor rebuilds it.  The
// interface must record the constructor and its arguments, not an anonymous
// record: `ptr const c_char` used to be written as
// (anon (const (prim c_char)) (const (prim c_char))), which no reader could
// elaborate, and `&i32`/`^i32` both collapsed to (anon (prim i32)).
// dump: sci

pub struct P {
    pub p: ptr const c_char,
    pub shared: &i32,
    pub exclusive: ^i32,
    pub owned: own u8,
}

pub fn first(x: ptr const c_char) -> ptr const c_char { return x; }
