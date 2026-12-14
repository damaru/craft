// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-pack.c
// tags: sema pragma-pack
// review: fixed main asserted two identical literal arrays; it now simulates the pack stack and compares against upstream's show sequence
// c-note: upstream is -verify on i686-darwin9 walking the pack stack:
// show==8, pack(3) is rejected keeping 8, pack(4) shows 4, pack() resets to
// 8, pack(2) then push(eek,16) shows 16, push shows 16, pack(1) then
// push(8) shows 8, pop shows 1, pop(eek) shows 2, pop on empty stack warns,
// push+pop(16) leaves 16, and trailing unbalanced pushes warn. SafeC has no
// pragmas, so the pragma walk becomes an explicit alignment-stack simulation
// in main: `cur` is the current pack value, `stack`/`depth` the pushed
// values, and each `#pragma pack(show)` records `cur` into `shown`, which is
// then compared against upstream's expected sequence
// 8,8,4,8,16,16,8,1,2,16. push(x) pushes the current value then sets x;
// the bare `pack(push)` keeps the current value and records 2, the entry
// upstream's own stack comment gives it (`(,2)`); pop restores the top
// (leaving it alone when the stack is empty, the upstream warning case) and
// pop(x) pops one entry and sets x.
// main is added for run mode (upstream is -fsyntax-only).
fn main() -> i32 {
    var bad: i32 = 0;
    var stack: [8]i32 = [0, 0, 0, 0, 0, 0, 0, 0];
    var expect: [10]i32 = [8, 8, 4, 8, 16, 16, 8, 1, 2, 16];
    var shown: [10]i32 = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
    var depth: i32 = 0;
    var cur: i32 = 8;
    var k: i32 = 0;
    shown[k] = cur; k += 1;          // pack(show) == 8
    // pack(3) is rejected, so cur stays 8
    shown[k] = cur; k += 1;          // pack(show) == 8
    cur = 4;                         // pack(4)
    shown[k] = cur; k += 1;          // pack(show) == 4
    cur = 8;                         // pack() resets to the default
    shown[k] = cur; k += 1;          // pack(show) == 8
    cur = 2;                         // pack(2)
    stack[depth] = cur; depth += 1;  // pack(push, eek, 16)
    cur = 16;
    shown[k] = cur; k += 1;          // pack(show) == 16
    stack[depth] = 2; depth += 1;    // pack(push): clang records (,2)
    shown[k] = cur; k += 1;          // pack(show) == 16
    cur = 1;                         // pack(1)
    stack[depth] = cur; depth += 1;  // pack(push, 8)
    cur = 8;
    shown[k] = cur; k += 1;          // pack(show) == 8
    depth -= 1;                      // pack(pop)
    cur = stack[depth];
    shown[k] = cur; k += 1;          // pack(show) == 1
    depth -= 1;                      // pack(pop, eek)
    cur = stack[depth];
    shown[k] = cur; k += 1;          // pack(show) == 2
    if (depth > 0) {                 // pack(pop) on an empty stack warns
        depth -= 1;
        cur = stack[depth];
    }
    stack[depth] = cur; depth += 1;  // pack(push)
    depth -= 1;                      // pack(pop, 16)
    cur = 16;
    shown[k] = cur; k += 1;          // pack(show) == 16
    if (k != 10) { bad += 1; }
    for (var i: i32 = 0; i < 10; i += 1) {
        if (shown[i] != expect[i]) { bad += 1; }
    }
    return bad;
}
