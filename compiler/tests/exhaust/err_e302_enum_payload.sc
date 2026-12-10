// expect: E302 line 7 col 5
// q: Q121
// A missing payload variant is named with its field witnesses; the i32
// fields print as a range, which is the range-witness defect below.
enum Msg { Ping, Text(str), Move(i32, i32) }
fn f(m: Msg) -> i32 {
    match m {
        Msg.Ping => { return 0; }
        Msg.Text(s) => { return 1; }
    };
    return 2;
}
