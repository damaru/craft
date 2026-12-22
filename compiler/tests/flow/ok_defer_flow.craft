// q: Q79 Q86
// Allowed `defer` control flow: a `defer` inside a loop runs on `break`,
// `continue` and fall-through, and nested blocks run their executed `defer`s
// in LIFO order before an enclosing block's `defer`s.  This is a `check`-mode
// fixture; C99 lowering and run-time LIFO order are M6's.
fn loop_defer(n: i32) -> i32 {
    var total: i32 = 0;
    var i: i32 = 0;
    while i < n {
        defer {
            total = total + 1;
        }
        if i == 2 {
            break;
        }
        i = i + 1;
        continue;
    }
    return total;
}

fn early_return(ok: bool) -> i32 {
    defer {
        // outer defer: runs after the inner block's defer
    }
    {
        defer {
            // inner defer: runs first when this block is left
        }
        if ok {
            return 1;
        }
    }
    defer {
        // not executed on the early return above
    }
    return 0;
}
