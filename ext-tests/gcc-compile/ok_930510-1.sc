// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930510-1.c
// tags: portable c89
// c-note: __const and register are dropped. The incomplete struct
// c-note: rule (only ever pointed to, never dereferenced) is given
// c-note: a dummy field as rule_s. The K&R parameters are typed;
// c-note: f (static time_t) falls off the end in C, so the
// c-note: accumulated value is returned.
type time_t = c_long;
struct rule_s {
    dummy: i32
}
const mon_lengths: [2][12]i32 = [[31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31], [31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]];
fn f(janfirst: time_t, year: i32, rulep: ptr rule_s, offset: c_long) -> time_t {
    var leapyear: i32 = 0;
    var value: time_t = 0;
    var i: i32 = 0;
    value = value + ((mon_lengths[leapyear as usize][i as usize] as c_long) * (86400 as c_long));
    return value;
}
