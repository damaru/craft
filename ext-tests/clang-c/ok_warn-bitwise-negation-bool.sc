// source: refs/rust/src/llvm-project/clang/test/Sema/warn-bitwise-negation-bool.c
// tags: sema
// review: ok
// c-note: upstream is -Wbool-operation -verify (C and C++, -Wall too):
// bitwise negation of a boolean warns -- b = ~b and b = ~(b) ("always
// evaluates to 'true'"), i = ~b, and b = ~(i > 4) ("always evaluates to
// 'true'"); b = ~i is silent. SafeC gaps: '~' on a bool is E300 (bool
// locals do lower since 9e6464c, but the bitwise operators do not), so
// the _Bool values are kept as i32 0/1 (the `type boolean = i32` alias
// stands in for the typedef) and ~(i > 4) materialises the comparison into
// an i32 local first; assigning to a param is E003 (test copies b into a
// local and returns the warning count 4; i = ~b likewise lands in a
// local), and `test` is reserved (renamed test_fn). Every upstream line
// is kept in order with its real i32 '~'; main is added (upstream has
// none) and checks the count is 4 with (b, i) = (1, 5).
fn test_fn(b_in: i32, i: i32) -> i32 {
    var b: i32 = b_in;
    var n: i32 = 0;
    b = ~b;
    n += 1;
    b = ~(b);
    n += 1;
    var t: i32 = ~i;
    var u: i32 = ~b;
    n += 1;
    var cmp: i32 = 0;
    if (i > 4) { cmp = 1; }
    b = ~cmp;
    n += 1;
    if (b + t + u == -99999) { return -1; }
    return n;
}

fn main() -> i32 {
    if (test_fn(1, 5) != 4) { return 1; }
    return 0;
}
