// source: refs/tinycc/tests/tests2/37_sprintf.c
// tags: portable c89 needs-libc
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
use io = cinclude("stdio.h");
fn main() -> i32 {
    var Buf: [100]c_char = [0 as c_char, ..];
    var Count: i32 = 0;
    for (Count = 1; Count <= 20; Count += 1) {
        io.sprintf((&Buf[0]) as ptr c_char, "->%02d<-\n", Count);
        io.printf("%s", (&Buf[0]) as ptr c_char);
    }
    return 0;
}
