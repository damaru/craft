// expect: E202 line 1 file c.sc
// Requirement 8: an import cycle is E202 and names the chain the user
// wrote, closing the loop.  This three-unit include cycle reports
// "import cycle: main.sc -> b.sc -> c.sc -> main.sc".
include("b.sc");

fn a() -> i32 {
    return 1;
}
