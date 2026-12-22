// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr62312.c
// tags: portable c99
// c-note: FunctionCallInfo is a ptr type alias to a named struct; the
// c-note: anonymous arg struct gets the name fcinfo_data. palloc, bar and
// c-note: baz are extern C declarations. The integer-to-pointer casts
// c-note: through char* are inside unsafe. The do-while(0) becomes
// c-note: while(true) with a tail break.
extern "C" {
    fn palloc(n: usize) -> ptr void;
    fn bar() -> i32;
    fn baz() -> void;
}
struct fcinfo_data {
    arg: [100]c_uint
}
type FunctionCallInfo = ptr fcinfo_data;
struct Interval {
    day: i32,
    month: i32
}
fn interval_pl(fcinfo: FunctionCallInfo) -> void {
    var span1: ptr Interval = null;
    var span2: ptr Interval = null;
    var result: ptr Interval = null;
    unsafe {
        span1 = (((*fcinfo).arg[0] as ptr c_char) as ptr Interval);
        span2 = (((*fcinfo).arg[1] as ptr c_char) as ptr Interval);
        result = palloc(sizeof(Interval)) as ptr Interval;
    }
    var cond: bool = false;
    unsafe {
        cond = (((*span1).month < 0) == ((*span2).month < 0)) && (!(((*result).month < 0) == ((*span1).month < 0)));
    }
    if (cond) {
        while (true) {
            if (bar() != 0) {
                baz();
            }
            break;
        }
    }
    unsafe {
        (*result).day = (*span1).day + (*span2).day;
    }
}
