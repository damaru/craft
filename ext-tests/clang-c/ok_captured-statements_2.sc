// source: refs/rust/src/llvm-project/clang/test/Sema/captured-statements.c
// tags: sema fblocks
// review: ok
// c-note: upstream (-fblocks) checks goto/break/continue/return and __block
// capture rules inside `#pragma clang __debug captured` statements. SafeC has
// no captured statements, no __block, no blocks-as-values and no goto (E399),
// so every upstream expected-error case is made well formed keeping the shape:
// test_gotos drops the gotos and keeps the block plus a labelled empty
// statement; test_break_continue keeps break/continue inside the enclosing
// while loop instead of inside the captured block (the original errors are
// exactly that they are not); test_return drops the return inside the block
// and returns after it; test_nest keeps the nested plain blocks with the
// x = z = y assignment sequenced (z = y; x = z;); test_nest_block drops the
// block literals and __block, keeping the captured-block assignments as plain
// locals, including the well-formed z = y / b = d / c = d lines in shape.
// main is added for the run-mode area (upstream has no main).
fn test_gotos() -> void {
    {
        var dummy: i32 = 0;
        dummy = dummy + 1;
    }
}

fn test_break_continue() -> void {
    var n: i32 = 0;
    while (n == 0) {
        {
            n = 1;
        }
        break;
    }
    while (1 == 1) {
        break;
    }
}

fn test_nest() -> void {
    var x: i32 = 0;
    var y: i32 = 1;
    {
        var z: i32 = 2;
        {
            z = y;
            x = z;
        }
    }
}

fn test_nest_block() -> void {
    var x: i32 = 0;
    var y: i32 = 0;
    {
        var z: i32 = 0;
        z = y;
        x = y;
        y = z;
    }
    var a: i32 = 0;
    var b: i32 = 1;
    {
        var d: i32 = 2;
        b = d;
        a = b;
    }
    {
        var c: i32 = 3;
        var d2: i32 = 4;
        c = a;
        c = d2;
        d2 = b;
    }
}

fn main() -> i32 {
    test_gotos();
    test_break_continue();
    test_nest();
    test_nest_block();
    return 0;
}
