// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr23929.c
// tags: portable c89
// c-note: z is a var parameter because the body steps it. The inner
// c-note: for with an empty increment is a while with x += 2 sequenced
// c-note: as two increments around the two stores. *z++ = b[x] is
// c-note: sequenced as store then z = z + 1 inside unsafe.
extern "C" {
    fn bar(b: ptr c_char) -> void;
}
fn foo(n: i32, var z: ptr c_char) -> void {
    var b: [2048]c_char = [0, ..];
    var y: i32 = 0;
    bar((&b[0]) as ptr c_char);
    for (var y2: i32 = 0; y2 < 60; y2 += 1) {
        if (n == 600) {
            var x: i32 = 0;
            while (x < 320) {
                unsafe {
                    *z = b[x];
                    z = z + 1;
                }
                x += 1;
                unsafe {
                    *z = b[x];
                    z = z + 1;
                }
                x += 1;
            }
        }
    }
}
