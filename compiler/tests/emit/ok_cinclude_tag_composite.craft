// q: Q74
// cinclude'd struct/union tag types (C spelling `struct NAME`) inside array
// and generic instantiations must still mangle to valid identifiers.
// flags: -I tests/cinclude/inc -I compiler/tests/cinclude/inc
use tags = cinclude("tags.h");

struct Hold { pub p: [2]ptr tags.struct_Fwd }

fn make() -> Hold {
    var p: ptr tags.struct_Fwd = null;
    return Hold { p: [p, p] };
}

fn pair() -> Result((ptr tags.struct_Point, ptr tags.struct_Fwd), i32) {
    var a: ptr tags.struct_Point = null;
    var b: ptr tags.struct_Fwd = null;
    return Ok((a, b));
}

fn main() -> i32 {
    const h = make();
    const _ = h;
    const _ = pair();
    return 0;
}
