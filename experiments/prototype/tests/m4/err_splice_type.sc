// err_splice_type.sc: a type error inside spliced code names the quote and the call site.
comptime fn add_bad() -> expr {
    return quote { 1 + true };
}

fn main() -> void {
    const v: i32 = add_bad();
}
