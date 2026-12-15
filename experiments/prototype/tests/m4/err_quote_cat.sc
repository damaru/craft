// err_quote_cat.sc: a stmt quote returned where an expr is required: error at the quote.
comptime fn bad() -> expr {
    return quote {
        var z: i32 = 1;
        z = 2;
    };
}

fn main() -> void {
    const v: i32 = bad();
}
