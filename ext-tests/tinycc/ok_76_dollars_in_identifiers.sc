// source: refs/tinycc/tests/tests2/76_dollars_in_identifiers.c
// tags: portable c89 needs-libc needs-cpp
// run: fred=10
// run: joe=20
// run: henry=30
// run: fred2=10
// run: joe2=20
// run: henry2=30
// run: fred10=100
// run: joe_10=2
// run: local=10
// run: a100$=100
// run: a$$=1000
// run: a$c$b=2121
// run: $100=10000
// run: $$$=money
// c-note: identifiers containing $ are renamed (SafeC identifiers
// c-note: have no $): $fred/joe$/hen$y macros become consts, locals
// c-note: $ a100$ a$$ a$c$b $100 $$$ become loc_d/a100d/a_dollar/
// c-note: a_c_b/d100 and the money string literal.
use io = cinclude("stdio.h");

const dollar_fred: i32 = 10;
const joe_dollar: i32 = 20;
const hen_dollar_y: i32 = 30;
fn main() -> i32 {
    io.printf("fred=%d\n", dollar_fred);
    io.printf("joe=%d\n", joe_dollar);
    io.printf("henry=%d\n", hen_dollar_y);
    io.printf("fred2=%d\n", dollar_fred);
    io.printf("joe2=%d\n", joe_dollar);
    io.printf("henry2=%d\n", hen_dollar_y);
    io.printf("fred10=%d\n", dollar_fred * 10);
    io.printf("joe_10=%d\n", joe_dollar / 10);
    var loc_d: i32 = 10;
    var a100d: i32 = 100;
    var a_dollar: i32 = 1000;
    var a_c_b: i32 = 2121;
    var d100: i32 = 10000;
    io.printf("local=%d\n", loc_d);
    io.printf("a100$=%d\n", a100d);
    io.printf("a$$=%d\n", a_dollar);
    io.printf("a$c$b=%d\n", a_c_b);
    io.printf("$100=%d\n", d100);
    io.printf("$$$=%s", "money");
    return 0;
}
