// source: refs/tinycc/tests/tests2/110_average.c
// tags: portable c89 needs-libc
// run: 15 2
// c-note: s->field is spelled (*s).field inside unsafe; the ptr
// c-note: parameter is var because the body writes through it;
// c-note: count++ sequenced as count = count + 1.
use io = cinclude("stdio.h");
struct stats_type { average: f64, count: i32 }
fn testc(var s: ptr stats_type, data: c_longlong) -> void {
    unsafe {
        (*s).average = (((*s).average * ((*s).count as f64) + (data as f64)) / (((*s).count as f64) + 1.0));
        (*s).count = (*s).count + 1;
    }
}
fn main() -> i32 {
    var s: stats_type = stats_type { average: 0.0, count: 0 };
    testc((&s) as ptr stats_type, 10 as c_longlong);
    testc((&s) as ptr stats_type, 20 as c_longlong);
    io.printf("%g %d\n", s.average, s.count);
    return 0;
}
