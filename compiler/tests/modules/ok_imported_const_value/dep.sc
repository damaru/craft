// A private compile-time constant named by a quote of a public `fn @`: its
// value is a `const` record in the interface, and the consumer's expansion
// needs it to decide the `when`.
const PICK: bool = true;

pub fn @pick(v: i32) -> i32 {
    return quote { when (PICK) { $v + 100 } else { $v } };
}
