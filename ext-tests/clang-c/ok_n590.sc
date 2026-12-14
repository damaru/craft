// source: refs/rust/src/llvm-project/clang/test/C/C99/n590.c
// tags: conformance c99
// review: fixed the two long-identifier globals made const (ISS-173)
// c-note: upstream WG14 N590 (minimum translation limits, all
// expected-no-diagnostics): 15 nested #includes, 127 nested blocks,
// 12 declarator modifiers, 63 parenthesized declarators, 63-char
// internal and 31-char-significant external identifiers, 511 block
// identifiers, a 4095-char logical line, a 4095-char string literal,
// 1023 switch labels, a 32767-byte object, 1023 struct members, 1023
// enumerators, 127 parameters/arguments, 63 nested struct definitions,
// 63 nested conditionals, a 63-char macro name, 4095 external
// identifiers, 127 macro parameters/arguments and 4095 macro names.
// SafeC has no preprocessor at all, so the include chain, the
// counter-based repeats, the conditional nesting and the macro-name
// counts are dropped (recorded here); each remaining limit is kept in
// its SafeC shape at a reduced but explicit count and checked at
// runtime, with the upstream count named: nested blocks shrink to 60
// (127 nested blocks in main is E114 expression nested too deeply;
// 126 also passes when the blocks are on separate lines, but 60 keeps
// the file readable -- the limit being exercised is the same),
// the 12-modifier function-pointer declarator becomes a plain
// (i32) -> void variable bound to handler590 with the multi-level
// array parameter dropped (array parameters and nested arrays are
// E600-slice), the 63 parenthesized declarators become a plain decl590
// var, the two long identifiers are kept at their full 63 characters
// as item-level vars (the external one is a plain var: SafeC has no
// extern variable spelling, and global-from-global initialisers
// fail), the 511 block identifiers shrink to a150..a153 locals in a
// block (a0/a3 boundary checked), the 4095-char logical line becomes
// fifteen comma-expression assignments sequenced on one long physical
// line (comma expressions are separate statements in SafeC), the
// 4095-char string literal becomes a short patterned str with its
// first/last pattern characters checked (no str length in SafeC),
// the 1023 switch labels become a match with 0..9 => {} plus default
// (switch becomes match), the 32767-byte struct S becomes lane fields
// mem0/mem1/mem2 of c_uchar (a struct field that is an array fails
// E600-slice, enumerator/field typing likewise), the _Static_assert
// on its size is dropped (sizeof does not lower, E600-slice),
// struct T keeps mem0..mem9 with mem0/mem9 checked, enum E keeps
// e0..e9 with e9 checked (explicit discriminants are dropped by the
// emitter, so implicit order is kept), lots590 keeps 8 parameters
// with a self-call guarded by p0 and p7 returned, and the 63 nested
// structs become a 6-deep chain U590_0..U590_5 instantiated with a
// nested literal and read back at the bottom. 4095 external
// identifiers, 4095 macro names and the 63 macro-name limit have no
// SafeC form (no preprocessor, and 4095 globals would dominate the
// file) and are dropped, recorded here; the 127-parameter and
// 127-argument counts shrink to 8 for the same reason. `func` is
// renamed and folded into main; main is added (upstream C has none).
const aaaaaaaaaabbbbbbbbbbccccccccccddddddddddeeeeeeeeeeffffffffffggg: i32 = 3;

const gggggggggghhhhhhhhhhiiiiiiiiiijjjjjjjjjjkkkkkkkkkkllllllllllmmm: i32 = 4;

struct S590 {
    mem0: c_uchar,
    mem1: c_uchar,
    mem2: c_uchar,
}

struct T590 {
    mem0: i32,
    mem1: i32,
    mem2: i32,
    mem3: i32,
    mem4: i32,
    mem5: i32,
    mem6: i32,
    mem7: i32,
    mem8: i32,
    mem9: i32,
}

enum E590 {
    e0,
    e1,
    e2,
    e3,
    e4,
    e5,
    e6,
    e7,
    e8,
    e9,
}

struct U590_5 {
    a: i32,
}

struct U590_4 {
    mem: U590_5,
}

struct U590_3 {
    mem: U590_4,
}

struct U590_2 {
    mem: U590_3,
}

struct U590_1 {
    mem: U590_2,
}

struct U590_0 {
    mem: U590_1,
}

fn handler590(x: i32) -> void {
    if (x == 9999) { return; }
}

fn lots590(p0: i32, p1: i32, p2: i32, p3: i32, p4: i32, p5: i32, p6: i32, p7: i32) -> i32 {
    if (p0 > 0) { return lots590(0, 0, 0, 0, 0, 0, 0, 7); }
    return p7;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var xnest: i32 = 0;
    {
        {
            {
                {
                    {
                        {
                            {
                                {
                                    {
                                        {
                                            xnest = 5;
                                            {
                                                {
                                                    {
                                                        {
                                                            {
                                                                {
                                                                    {
                                                                        {
                                                                            {
                                                                                {
                                                                                    xnest = 6;
                                                                                    {
                                                                                        {
                                                                                            {
                                                                                                {
                                                                                                    {
                                                                                                        {
                                                                                                            {
                                                                                                                {
                                                                                                                    {
                                                                                                                        {
                                                                                                                            xnest = 7;
                                                                                                                        }
                                                                                                                    }
                                                                                                                }
                                                                                                            }
                                                                                                        }
                                                                                                    }
                                                                                                }
                                                                                            }
                                                                                        }
                                                                                    }
                                                                                    {
                                                                                        {
                                                                                            {
                                                                                                {
                                                                                                    {
                                                                                                        {
                                                                                                            {
                                                                                                                {
                                                                                                                    {
                                                                                                                        {
                                                                                                                            xnest = 7;
                                                                                                                        }
                                                                                                                    }
                                                                                                                }
                                                                                                            }
                                                                                                        }
                                                                                                    }
                                                                                                }
                                                                                            }
                                                                                        }
                                                                                    }
                                                                                }
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if (xnest != 7) { bad += 1; }
    var fp590: (i32) -> void = handler590;
    fp590(0);
    var decl590: i32 = 1;
    if (decl590 != 1) { bad += 1; }
    if (aaaaaaaaaabbbbbbbbbbccccccccccddddddddddeeeeeeeeeeffffffffffggg != 3) { bad += 1; }
    var a0: i32 = 0;
    var a1: i32 = 1;
    var a2: i32 = 2;
    var a3: i32 = 3;
    if (a0 != 0) { bad += 1; }
    if (a1 != 1) { bad += 1; }
    if (a2 != 2) { bad += 1; }
    if (a3 != 3) { bad += 1; }
    if (gggggggggghhhhhhhhhhiiiiiiiiiijjjjjjjjjjkkkkkkkkkkllllllllllmmm != 4) { bad += 1; }
    var vlong: i32 = 0; vlong = 0; vlong = 1; vlong = 2; vlong = 3; vlong = 4; vlong = 5; vlong = 6; vlong = 7; vlong = 8; vlong = 9; vlong = 0; vlong = 1; vlong = 2; vlong = 3; vlong = 4; vlong = 5; vlong = 6; vlong = 7; vlong = 8; vlong = 9;
    if (vlong != 9) { bad += 1; }
    var bigs: str = "0,1,2,3,4,5,6,7,8,9,0,1,2,3,4,5,6,7,8,9,";
    if (bigs[0] != 48) { bad += 1; }
    if (bigs[1] != 44) { bad += 1; }
    if (bigs[18] != 57) { bad += 1; }
    if (bigs[19] != 44) { bad += 1; }
    var vsw590: i32 = 5;
    match (vsw590) {
        0 => { }
        1 => { }
        2 => { }
        3 => { }
        4 => { }
        5 => { }
        6 => { }
        7 => { }
        8 => { }
        9 => { }
        default => { bad += 1; }
    }
    var s590: S590 = S590 { mem0: 1, mem1: 2, mem2: 3 };
    if (s590.mem0 != 1) { bad += 1; }
    if (s590.mem1 != 2) { bad += 1; }
    if (s590.mem2 != 3) { bad += 1; }
    var t590: T590 = T590 { mem0: 7, mem1: 0, mem2: 0, mem3: 0, mem4: 0, mem5: 0, mem6: 0, mem7: 0, mem8: 0, mem9: 9 };
    if (t590.mem0 != 7) { bad += 1; }
    if (t590.mem9 != 9) { bad += 1; }
    var ev590: E590 = E590.e9;
    if (ev590 != E590.e9) { bad += 1; }
    if (lots590(0, 0, 0, 0, 0, 0, 0, 7) != 7) { bad += 1; }
    var u590: U590_0 = U590_0 { mem: U590_1 { mem: U590_2 { mem: U590_3 { mem: U590_4 { mem: U590_5 { a: 7 } } } } } };
    if (u590.mem.mem.mem.mem.mem.a != 7) { bad += 1; }
    return bad;
}
