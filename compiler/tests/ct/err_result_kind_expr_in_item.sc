// expect: E310 line 9
// Req 19.2 / AC-19.2: a compile-time call whose syntax result has the wrong
// kind for its position is E310 at the call.  An expression result in item
// position is the example the requirement names.  E605 stays for quote and
// splice categories (`tests/quote/err_quote_cat.sc`).
comptime fn ex() -> expr {
    return quote { 1 + 2 };
}
ex();
fn main() -> i32 { return 0; }
