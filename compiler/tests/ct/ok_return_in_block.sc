// mode: run
// A `return` inside a block expression ends the CALL (CT-H7).  The block
// expression path used to turn it into the block's own value and clear
// `cx->returned`, so the rest of the body kept running and its tail won:
// `var x: i32 = { return 1; }; return 2;` yielded 2.
use m = include("../../std/meta.sc");

comptime fn from_let_initialiser() -> i32 {
    var x: i32 = { return 1; };
    return 2;
}

comptime fn from_statement_block() -> i32 {
    {
        return 7;
    }
    9
}

comptime fn from_nested_blocks() -> i32 {
    {
        {
            return 3;
        }
    }
    {
        4
    }
}

comptime fn from_assignment() -> i32 {
    var y: i32 = 0;
    y = { return 11; };
    return 12;
}

// A block that does NOT return keeps its tail value, so the two paths are
// still distinguishable.
comptime fn tail_of_block() -> i32 {
    var z: i32 = { 40 + 2 };
    return z;
}

m.assert(from_let_initialiser() == 1, "return in a let initialiser block");
m.assert(from_statement_block() == 7, "return in a statement block");
m.assert(from_nested_blocks() == 3, "return in a nested block");
m.assert(from_assignment() == 11, "return in an assignment source block");
m.assert(tail_of_block() == 42, "a block that does not return keeps its tail");

fn main() -> i32 {
    return 0;
}
