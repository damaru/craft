// source: refs/tinycc/tests/tests2/61_integers.c
// tags: portable c89 needs-libc
// run: 18/21=0
// run: 18%21=18
// run: 41/21=1
// run: 41%21=20
// run: 42/21=2
// run: 42%21=0
// run: 43/21=2
// run: 43%21=1
// run: 126/21=6
// run: 126%21=0
// run: 131/21=6
// run: 131%21=5
// run: (UINT_MAX/2+3)/2=1073741825
// run: (UINT_MAX/2+3)%2=0
// run: 18/-21=0
// run: 18%-21=18
// run: 41/-21=4294967295
// run: 41%-21=20
// run: 42/-21=4294967294
// run: 42%-21=0
// run: 43/-21=4294967294
// run: 43%-21=1
// run: 126/-21=4294967290
// run: 126%-21=0
// run: 131/-21=4294967290
// run: 131%-21=5
// run: (UINT_MAX/2+3)/-2=0
// run: (UINT_MAX/2+3)%-2=2147483650
// run: -18/21=0
// run: -18%21=4294967278
// run: -41/21=4294967295
// run: -41%21=4294967276
// run: -42/21=4294967294
// run: -42%21=0
// run: -43/21=4294967294
// run: -43%21=4294967295
// run: -126/21=4294967290
// run: -126%21=0
// run: -131/21=4294967290
// run: -131%21=4294967291
// run: -(UINT_MAX/2+3)/2=1073741823
// run: -(UINT_MAX/2+3)%2=0
// run: -18/-21=0
// run: -18%-21=4294967278
// run: -41/-21=1
// run: -41%-21=4294967276
// run: -42/-21=2
// run: -42%-21=0
// run: -43/-21=2
// run: -43%-21=4294967295
// run: -126/-21=6
// run: -126%-21=0
// run: -131/-21=6
// run: -131%-21=4294967291
// run: -(UINT_MAX/2+3)/-2=0
// run: -(UINT_MAX/2+3)%-2=2147483646
// c-note: the small-value divisions are C int arithmetic
// c-note: (signed, truncating toward zero) cast to c_uint for
// c-note: %u printing, matching the C conversion of the int
// c-note: result. UINT_MAX lines stay in c_uint: UINT_MAX is
// c-note: (0-1) in c_uint (literal 4294967295 is E313, TI-06;
// c-note: limits macros are not exposed, TI-31), and -2 in
// c-note: those expressions converts to c_uint as in C.
use io = cinclude("stdio.h");
fn main() -> i32 {
    var um: c_uint = (0 as c_uint) - (1 as c_uint);
    var half3: c_uint = (um / (2 as c_uint)) + (3 as c_uint);
    io.printf("18/21=%u\n", ((18 as i32) / (21 as i32)) as c_uint);
    io.printf("18%21=%u\n", ((18 as i32) % (21 as i32)) as c_uint);
    io.printf("41/21=%u\n", ((41 as i32) / (21 as i32)) as c_uint);
    io.printf("41%21=%u\n", ((41 as i32) % (21 as i32)) as c_uint);
    io.printf("42/21=%u\n", ((42 as i32) / (21 as i32)) as c_uint);
    io.printf("42%21=%u\n", ((42 as i32) % (21 as i32)) as c_uint);
    io.printf("43/21=%u\n", ((43 as i32) / (21 as i32)) as c_uint);
    io.printf("43%21=%u\n", ((43 as i32) % (21 as i32)) as c_uint);
    io.printf("126/21=%u\n", ((126 as i32) / (21 as i32)) as c_uint);
    io.printf("126%21=%u\n", ((126 as i32) % (21 as i32)) as c_uint);
    io.printf("131/21=%u\n", ((131 as i32) / (21 as i32)) as c_uint);
    io.printf("131%21=%u\n", ((131 as i32) % (21 as i32)) as c_uint);
    io.printf("(UINT_MAX/2+3)/2=%u\n", half3 / (2 as c_uint));
    io.printf("(UINT_MAX/2+3)%2=%u\n", half3 % (2 as c_uint));
    io.printf("18/-21=%u\n", ((18 as i32) / ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("18%-21=%u\n", ((18 as i32) % ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("41/-21=%u\n", ((41 as i32) / ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("41%-21=%u\n", ((41 as i32) % ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("42/-21=%u\n", ((42 as i32) / ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("42%-21=%u\n", ((42 as i32) % ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("43/-21=%u\n", ((43 as i32) / ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("43%-21=%u\n", ((43 as i32) % ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("126/-21=%u\n", ((126 as i32) / ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("126%-21=%u\n", ((126 as i32) % ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("131/-21=%u\n", ((131 as i32) / ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("131%-21=%u\n", ((131 as i32) % ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("(UINT_MAX/2+3)/-2=%u\n", half3 / ((0 as c_uint) - (2 as c_uint)));
    io.printf("(UINT_MAX/2+3)%-2=%u\n", half3 % ((0 as c_uint) - (2 as c_uint)));
    io.printf("-18/21=%u\n", (((0 as i32) - (18 as i32)) / (21 as i32)) as c_uint);
    io.printf("-18%21=%u\n", (((0 as i32) - (18 as i32)) % (21 as i32)) as c_uint);
    io.printf("-41/21=%u\n", (((0 as i32) - (41 as i32)) / (21 as i32)) as c_uint);
    io.printf("-41%21=%u\n", (((0 as i32) - (41 as i32)) % (21 as i32)) as c_uint);
    io.printf("-42/21=%u\n", (((0 as i32) - (42 as i32)) / (21 as i32)) as c_uint);
    io.printf("-42%21=%u\n", (((0 as i32) - (42 as i32)) % (21 as i32)) as c_uint);
    io.printf("-43/21=%u\n", (((0 as i32) - (43 as i32)) / (21 as i32)) as c_uint);
    io.printf("-43%21=%u\n", (((0 as i32) - (43 as i32)) % (21 as i32)) as c_uint);
    io.printf("-126/21=%u\n", (((0 as i32) - (126 as i32)) / (21 as i32)) as c_uint);
    io.printf("-126%21=%u\n", (((0 as i32) - (126 as i32)) % (21 as i32)) as c_uint);
    io.printf("-131/21=%u\n", (((0 as i32) - (131 as i32)) / (21 as i32)) as c_uint);
    io.printf("-131%21=%u\n", (((0 as i32) - (131 as i32)) % (21 as i32)) as c_uint);
    io.printf("-(UINT_MAX/2+3)/2=%u\n", ((0 as c_uint) - half3) / (2 as c_uint));
    io.printf("-(UINT_MAX/2+3)%2=%u\n", ((0 as c_uint) - half3) % (2 as c_uint));
    io.printf("-18/-21=%u\n", (((0 as i32) - (18 as i32)) / ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("-18%-21=%u\n", (((0 as i32) - (18 as i32)) % ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("-41/-21=%u\n", (((0 as i32) - (41 as i32)) / ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("-41%-21=%u\n", (((0 as i32) - (41 as i32)) % ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("-42/-21=%u\n", (((0 as i32) - (42 as i32)) / ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("-42%-21=%u\n", (((0 as i32) - (42 as i32)) % ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("-43/-21=%u\n", (((0 as i32) - (43 as i32)) / ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("-43%-21=%u\n", (((0 as i32) - (43 as i32)) % ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("-126/-21=%u\n", (((0 as i32) - (126 as i32)) / ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("-126%-21=%u\n", (((0 as i32) - (126 as i32)) % ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("-131/-21=%u\n", (((0 as i32) - (131 as i32)) / ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("-131%-21=%u\n", (((0 as i32) - (131 as i32)) % ((0 as i32) - (21 as i32))) as c_uint);
    io.printf("-(UINT_MAX/2+3)/-2=%u\n", ((0 as c_uint) - half3) / ((0 as c_uint) - (2 as c_uint)));
    io.printf("-(UINT_MAX/2+3)%-2=%u\n", ((0 as c_uint) - half3) % ((0 as c_uint) - (2 as c_uint)));
    return 0;
}
