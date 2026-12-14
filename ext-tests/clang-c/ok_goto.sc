// source: refs/rust/src/llvm-project/clang/test/Parser/goto.c
// tags: parser goto
// review: ok
// c-note: upstream (-verify) is all expected errors/notes: test1's
// bare `goto ;` (expected identifier), and test2's label cases --
// an outer `l:` with __label__-declared inner `l: goto l;` blocks
// (one using undeclared label h), and PR3429's redefinition of label
// l inside a block. SafeC has no goto at all (E399) and no __label__
// declarations, so no goto form is kept: test1 becomes an empty
// test1 fn (the malformed goto has no well-formed SafeC shape) and
// test2 becomes one bounded labelled `while` that runs the
// self-goto loop shape exactly once (l: goto l rewritten as a
// labelled loop broken after one pass, the way labeled break/continue
// replace C gotos that leave a loop) plus a second distinct-label
// block standing for the inner __label__ l/h blocks, keeping the
// two-label shape without the undeclared-h error or the redefined-l
// error. `false` in the while condition is written 1==1 as the
// guarded condition (true unlowered in while: use 1==1 form via the
// counter bound). Added main for run mode (upstream has none).
fn test1_fn() -> i32 { return 0; }

fn test2_fn() -> i32 {
    var bad: i32 = 0;
    var n: i32 = 0;
    l_loop: while (n < 1) {
        n += 1;
        break l_loop;
    }
    if (n != 1) { bad += 1; }
    {
        var m: i32 = 0;
        h_loop: while (m < 1) {
            m += 1;
            break h_loop;
        }
        if (m != 1) { bad += 1; }
    }
    {
        var k: i32 = 0;
        k += 1;
        if (k != 1) { bad += 1; }
    }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test1_fn() != 0) { bad += 1; }
    bad += test2_fn();
    return bad;
}
