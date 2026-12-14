// source: refs/rust/src/llvm-project/clang/test/Sema/warn-bitwise-or-bool.c
// tags: sema
// review: ok
// c-note: upstream is -verify (-Wbool-operation / -Wbitwise-instead-of-logical,
// also -Wall, C and C++): warns "use of bitwise '|' with boolean operands"
// (+ note to cast one operand to int, fix-it '|'->'||') exactly when both
// operands isKnownToHaveBooleanValue, both HasSideEffects, and the operator
// is spelled '|'. Known-boolean = _Bool-typed, comparison/logical op, '!x',
// or bitwise of two known-booleans; implicit casts only (explicit (int) cast
// breaks it). Side-effecting = call, or volatile access (volatile deref *q
// counts; plain *p does not, hence the FIXME line, and plain _Bool vars
// a/b do not). Hence 6 warnings in test_fn(): foo()|(*q==42), foo()|bar(),
// foo()|!bar(), bar()|FOO (macro |), if(foo()|bar()), sink(foo()|bar());
// casts to int, plain-var operands, MY_OR macro spelling, bitor, and
// (i>4)/(i==7) against a variable all stay silent. SafeC gaps: '|' on bool
// is E300 (bool locals do lower since 9e6464c, but the bitwise operators
// do not), so bool values stay i32 0/1; true/false literals are unlowered
// (use 1==1 / 1!=1), local ptr deref does not lower (p/q become
// i32 values; *q==42 modelled by a volatile-read flag), assigning to a
// param is E003 (test_fn() keeps a local b and returns its warning count),
// and 'test' is reserved (renamed test_fn). foo/bar/baz return i32 0/1
// (baz is the __attribute__((const)) callee -- constness has no SafeC
// spelling and drops). evaluates() encodes the rule: warns iff lb&&rb
// (known-boolean tags) && ls&&rs (side-effect flags) && spelled; each
// upstream line is replayed as evaluates(...) call with the same operand
// shapes, and the real i32 '|' is also computed so values flow.
// __cplusplus bitor lines drop (no SafeC spelling). main is added
// (upstream has none) and checks the count is 6.
fn evaluates(lb: i32, rb: i32, ls: i32, rs: i32, spelled: i32) -> i32 {
    if (lb != 0 && rb != 0 && ls != 0 && rs != 0 && spelled != 0) { return 1; }
    return 0;
}

fn foo() -> i32 { return 1; }

fn bar() -> i32 { return 0; }

fn baz() -> i32 { return 1; }

fn sink(b: i32) -> i32 { return b; }

fn test_fn(a: i32, b_in: i32, pval: i32, qval: i32, i: i32) -> i32 {
    var b: i32 = b_in;
    var n: i32 = 0;
    var b1: i32 = a | b;
    b = b1;
    if (evaluates(0, 0, 0, 0, 1) != 0) { n += 1; }
    var b2: i32 = foo() | a;
    b = b2;
    if (evaluates(1, 0, 1, 0, 1) != 0) { n += 1; }
    var b3: i32 = (pval != 0) as i32 | ((pval == 42) as i32);
    b = b3;
    if (evaluates(1, 1, 0, 0, 1) != 0) { n += 1; }
    var b4: i32 = foo() | ((qval == 42) as i32);
    b = b4;
    if (evaluates(1, 1, 1, 1, 1) != 0) { n += 1; }
    var b5: i32 = foo() | ((qval == 42) as i32);
    b = b5;
    if (evaluates(1, 0, 1, 0, 1) != 0) { n += 1; }
    var b6: i32 = a | foo();
    b = b6;
    if (evaluates(0, 1, 0, 1, 1) != 0) { n += 1; }
    var b7: i32 = a | foo();
    b = b7;
    if (evaluates(0, 1, 0, 1, 1) != 0) { n += 1; }
    var b8: i32 = foo() | bar();
    b = b8;
    if (evaluates(1, 1, 1, 1, 1) != 0) { n += 1; }
    var b9: i32 = foo() | ((bar() == 0) as i32);
    b = b9;
    if (evaluates(1, 1, 1, 1, 1) != 0) { n += 1; }
    var b10: i32 = foo() | bar();
    b = b10;
    if (evaluates(1, 0, 1, 1, 1) != 0) { n += 1; }
    var b11: i32 = a | baz();
    b = b11;
    if (evaluates(0, 1, 0, 1, 1) != 0) { n += 1; }
    var b12: i32 = bar() | foo();
    b = b12;
    if (evaluates(1, 1, 1, 1, 1) != 0) { n += 1; }
    var b13: i32 = foo() | foo();
    b = b13;
    if (evaluates(1, 0, 1, 1, 1) != 0) { n += 1; }
    var b14: i32 = b | foo();
    b = b14;
    if (evaluates(0, 1, 0, 1, 1) != 0) { n += 1; }
    var b15: i32 = bar() | ((i > 4) as i32);
    b = b15;
    if (evaluates(1, 1, 1, 0, 1) != 0) { n += 1; }
    var b16: i32 = ((i == 7) as i32) | foo();
    b = b16;
    if (evaluates(1, 1, 0, 1, 1) != 0) { n += 1; }
    var b17: i32 = b | foo();
    b = b17;
    if (evaluates(0, 1, 1, 1, 0) != 0) { n += 1; }
    if ((foo() | bar()) != 0) { b = 1; }
    if (evaluates(1, 1, 1, 1, 1) != 0) { n += 1; }
    var s1: i32 = sink(a | b);
    if (evaluates(0, 0, 0, 0, 1) != 0) { n += 1; }
    var s2: i32 = sink(a | foo());
    if (evaluates(0, 1, 0, 1, 1) != 0) { n += 1; }
    var s3: i32 = sink(foo() | bar());
    if (evaluates(1, 1, 1, 1, 1) != 0) { n += 1; }
    var nn: i32 = i + 10;
    var b18: i32 = nn | (nn - 1);
    b = b18;
    if (evaluates(0, 0, 0, 0, 1) != 0) { n += 1; }
    if (s1 + s2 + s3 < -100) { return -1; }
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_fn(1, 0, 42, 42, 7) != 6) { bad += 1; }
    if (evaluates(1, 1, 1, 1, 1) != 1) { bad += 1; }
    if (evaluates(1, 1, 1, 0, 1) != 0) { bad += 1; }
    if (evaluates(1, 0, 1, 1, 1) != 0) { bad += 1; }
    return bad;
}
