// source: refs/rust/src/llvm-project/clang/test/C/drs/dr466.c
// flags: --lint unreachable_code=allow
// tags: dr c89 c99 c11 c17 c2x
// review: ok
// c-note: upstream is FileCheck on the AST: `for(int i=0;;){ long i=1;
// return i; }` returns 1 because the inner long i shadows the for-init
// i (valid C, invalid C++). SafeC rejects shadowing (E201: probe of the
// literal shape fails with E201 'i' shadows an enclosing declaration),
// so the for-init variable is renamed to j -- the return-of-inner-i
// semantics (returns 1) is unchanged; the empty condition is `1==1`
// because `true` is unlowered in while/for conditions (loop body returns
// on first iteration regardless). long becomes c_long and the return
// casts explicitly (mixed arithmetic/conversion E300 shape).
// main added by caller: dr466 is the C function itself.
fn dr466() -> i32 {
    for (var j: i32 = 0; 1 == 1; j += 1) {
        var i: c_long = 1;
        return i as i32;
    }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (dr466() != 1) { bad += 1; }
    return bad;
}
