// source: refs/rust/src/llvm-project/clang/test/Sema/ptrauth-indirect-goto.c
// tags: sema
// review: ok
// c-note: upstream -verify with -fptrauth-indirect-gotos: &&l1-&&l1, &&l1-&&l2 (static diffs[] and diff_32) error 'subtraction of address-of-label expressions is not supported', goto *(&&l1+diff_32) errors 'addition ... not supported'. SafeC has no goto at all (E399) and no computed goto / label addresses; local/global ptr do not lower (use integers). Label addresses become i32 handles (l1=0, l2=1): addrs[] becomes a [2]i32 array local, the two subtractions become well-formed integer differences (0 and -1) keeping the shape, diff_32 is that difference, and goto *(&&l1+diff_32) becomes a match dispatch on (l1+diff) selecting arm 0/1 which return 0/1 -- the well-formed counterpart of the error goto, with the l1:/l2: targets preserved as arms. main added? No: f() already returns; main added (C has none) calling f and checking 0.
fn f() -> i32 {
    var addrs: [2]i32 = [0, 1];
    var d0: i32 = addrs[0] - addrs[0];
    var d1: i32 = addrs[0] - addrs[1];
    var diff_32: i32 = addrs[0] - addrs[1];
    var tgt: i32 = 0 + diff_32 + 1;
    var r: i32 = 0;
    match (tgt) {
        0 => { r = 0; }
        1 => { r = 1; }
        default => { r = d0 + d1; }
    }
    return r;
}
fn main() -> i32 {
    if (f() != 0) { return 1; }
    return 0;
}
