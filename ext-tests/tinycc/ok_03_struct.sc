// source: refs/tinycc/tests/tests2/03_struct.c
// tags: portable c89 needs-libc gcc-ext
// run: 03_struct.c:14: warning: attribute '__cleanup__' ignored on type
// run: 12
// run: 34
// run: 12
// run: 34
// run: 56
// run: 78
// run: ~fred()
// c-note: __cleanup__ on the type is ignored by C (see the warning
// c-note: in the run lines); the __cleanup__ on bloggs is emulated by
// c-note: an explicit fred_cleanup call before return, preserving the
// c-note: single ~fred() print at scope exit. The forward struct decl
// c-note: is dropped and fred$ is renamed (param this renamed tp).
use io = cinclude("stdio.h");
struct fred { boris: i32, natasha: i32 }
fn fred_cleanup(tp: ptr fred) -> void {
    io.printf("~fred()\n");
}
fn main() -> i32 {
    var bloggs: fred = fred { boris: 0, natasha: 0 };
    bloggs.boris = 12;
    bloggs.natasha = 34;
    io.printf("%d\n", bloggs.boris);
    io.printf("%d\n", bloggs.natasha);
    var jones: [2]fred = [fred { boris: 0, natasha: 0 }, fred { boris: 0, natasha: 0 }];
    jones[0].boris = 12;
    jones[0].natasha = 34;
    jones[1].boris = 56;
    jones[1].natasha = 78;
    io.printf("%d\n", jones[0].boris);
    io.printf("%d\n", jones[0].natasha);
    io.printf("%d\n", jones[1].boris);
    io.printf("%d\n", jones[1].natasha);
    fred_cleanup((&bloggs) as ptr fred);
    return 0;
}
