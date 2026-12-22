// dump: sir
// q: Q83
// return from branches and nested blocks, including a void return.
fn early(n: i32) -> i32 {
    if n < 0 {
        return -1;
    }
    if n == 0 {
        return 0;
    }
    {
        const x: i32 = n + 1;
        return x;
    }
}

fn void_return(n: i32) -> void {
    if n > 0 {
        return;
    }
}
