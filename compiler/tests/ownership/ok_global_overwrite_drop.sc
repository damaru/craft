// dump: drops
// q: Q143 Q43
// Q143: globals are never dropped at exit, but an overwriting assignment to
// a var global drops the old value.
var G: Option(own(i32)) = Option.None;

fn main() -> i32 {
    unsafe {
        G = Option.Some(box(1));
        G = Option.Some(box(2));
    }
    return 0;
}
