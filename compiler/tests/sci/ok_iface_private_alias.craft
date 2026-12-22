// dump: sci
// ISS-130: a private `type` alias named by an exported signature keeps its
// target across the interface boundary. `(hidden Int alias)` carries no
// signature, so the writer also emits a hidden-export record with the target,
// and the chain alias shows it follows one alias to another.

type Int = i32;
type Count = Int;

pub fn make_int(v: i32) -> Int { return v; }

pub fn add(a: Count, b: Count) -> Count { return a + b; }

fn helper(v: Int) -> Int { return v; }
