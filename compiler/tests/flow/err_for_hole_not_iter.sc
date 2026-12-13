// expect: E505 line 6
// A type hole stays an unresolved type: it is not an iterator, and the loop
// must say so instead of typing its body with an error type.
fn main() -> i32 {
    var o: Option(_) = Option.Some(1);
    for x in o { }
    return 0;
}
