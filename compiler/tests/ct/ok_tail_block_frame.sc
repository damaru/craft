// mode: run
// The tail of a block is evaluated in that block's own frame.  Once a block's
// statement list had run, ct_eval_block_ct restored cx->block, so the tail
// resolved its names in the ENCLOSING scope and lost everything the body had
// declared: `sizeof(meta.type_of(y))` over a `const y` declared one line above
// reported `E200: unresolved name 'y'`.
use m = include("../../std/meta.sc");

// The tail of a `comptime fn` body reads a const declared in the body.
comptime fn sz_tail(x: u32) -> usize {
    const y: u32 = x;
    sizeof(m.type_of(y))
}

// The tail of a block expression reads a const declared in that block.
comptime fn block_ret() -> usize {
    return { const z: u64 = 1; sizeof(m.type_of(z)) };
}

// ... and still sees the enclosing body's parameter.
comptime fn block_local(x: u8) -> usize {
    var q: usize = { const w: u8 = x; sizeof(m.type_of(w)) };
    return q;
}

// Two bodies may each declare a `y` of a different type: each tail must see
// its OWN frame, so the second one is not resolved in the first's.
comptime fn second_y() -> usize {
    const y: i64 = 1;
    sizeof(m.type_of(y))
}

m.static_assert(sz_tail(1) == 4, "a comptime fn tail sees the body's const");
m.static_assert(block_ret() == 8, "a block expression's tail sees its const");
m.static_assert(block_local(1) == 1, "a block tail sees the body's parameter");
m.static_assert(second_y() == 8, "each body tail sees its own const");

fn main() -> i32 {
    return 0;
}
