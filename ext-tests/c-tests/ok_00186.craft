// source: refs/c-testsuite/tests/single-exec/00186.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: ->01<-
// run: ->02<-
// run: ->03<-
// run: ->04<-
// run: ->05<-
// run: ->06<-
// run: ->07<-
// run: ->08<-
// run: ->09<-
// run: ->10<-
// run: ->11<-
// run: ->12<-
// run: ->13<-
// run: ->14<-
// run: ->15<-
// run: ->16<-
// run: ->17<-
// run: ->18<-
// run: ->19<-
// run: ->20<-
// c-note: sprintf and printf come from <stdio.h>; Count++ is Count += 1
extern "C" {
    fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_int;
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var Buf: [100]c_char = [0, ..];
    var Count: i32 = 1;
    for (Count = 1; Count <= 20; Count += 1) {
        var r1: c_int = sprintf(raw_ptr(Buf) as ptr c_char, "->%02d<-\n", Count);
        var r2: c_int = printf("%s", raw_ptr(Buf) as ptr const c_char);
    }
    return 0;
} }
