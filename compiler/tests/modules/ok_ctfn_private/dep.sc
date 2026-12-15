// A private `comptime fn` a public `comptime fn` names: the interface records it as both a
// hidden name and a ctfn record, and the consumer's expansion of `mk` calls
// `helper`. Both records must fill the same stub, or the consumer resolves the
// one with no body and reports E601.

comptime fn helper(x: i32) -> i32 { return quote { $x * 2 }; }

pub comptime fn mk(v: i32) -> i32 { return quote { helper($v) }; }
