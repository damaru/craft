// source: refs/tinycc/tests/tests2/70_floating_point_literals.c
// tags: portable c99 needs-libc gcc-ext
// run: 0.123000
// run: 122999996416.000000
// run: 0.000000
// run: 122999996416.000000
// run:
// run: 123.123001
// run: 123122997002240.000000
// run: 0.000000
// run: 123122997002240.000000
// run:
// run: 123.000000
// run: 123000003231744.000000
// run: 0.000000
// run: 123000003231744.000000
// run:
// run: 123000003231744.000000
// run: 0.000000
// run: 123000003231744.000000
// run:
// run:
// run: 428.000000
// run: 0.000026
// run: 428.000000
// run: 4096.000000
// run: 1099511627776.000000
// run:
// run: 1756112.000000
// run: 0.104672
// run: 1756592.000000
// run:
// run: 1753088.000000
// run: 0.104492
// run: 1753088.000000
// run:
// run: 1753088.000000
// run: 0.104492
// run: 1753088.000000
// run:
// run:
// run: 3424.000000
// run: 0.000204
// run: 3424.000000
// run:
// run: 1756112.000000
// run: 0.104672
// run: 1756112.000000
// run:
// run: 1753088.000000
// run: 0.104492
// run: 1753088.000000
// run:
// run: 1753088.000000
// run: 0.104492
// run: 1753088.000000
// run:
// c-note: literal suffixes (f/F/L) are dropped. Hex float and TCC
// c-note: binary float literals are folded to exact decimal f64
// c-note: literals (same binary values). long double maps to f64
// c-note: and %Lf formats become %f.
use io = cinclude("stdio.h");
fn main() -> i32 {
    var fa0: f32 = 0.123;
    var fa1: f32 = 123000000000.0;
    var fa2: f32 = 1.23e-13;
    var fa3: f32 = 123000000000.0;
    io.printf("%f\n%f\n%f\n%f\n\n", fa0, fa1, fa2, fa3);
    var fb0: f32 = 123.123;
    var fb1: f32 = 123123000000000.0;
    var fb2: f32 = 1.23123e-10;
    var fb3: f32 = 123123000000000.0;
    io.printf("%f\n%f\n%f\n%f\n\n", fb0, fb1, fb2, fb3);
    var fc0: f32 = 123.0;
    var fc1: f32 = 123000000000000.0;
    var fc2: f32 = 1.23e-10;
    var fc3: f32 = 123000000000000.0;
    io.printf("%f\n%f\n%f\n%f\n\n", fc0, fc1, fc2, fc3);
    var fd0: f32 = 123000000000000.0;
    var fd1: f32 = 1.23e-10;
    var fd2: f32 = 123000000000000.0;
    io.printf("%f\n%f\n%f\n\n", fd0, fd1, fd2);
    io.printf("\n");
    var da0: f64 = 428.0;
    var da1: f64 = 0.000025510787963867188;
    var da2: f64 = 428.0;
    var da3: f64 = 4096.0;
    var da4: f64 = 1099511627776.0;
    io.printf("%f\n%f\n%f\n%f\n%f\n\n", da0, da1, da2, da3, da4);
    var db0: f64 = 1756112.0;
    var db1: f64 = 0.10467243194580078;
    var db2: f64 = 1756592.0;
    io.printf("%f\n%f\n%f\n\n", db0, db1, db2);
    var dc0: f64 = 1753088.0;
    var dc1: f64 = 0.1044921875;
    var dc2: f64 = 1753088.0;
    io.printf("%f\n%f\n%f\n\n", dc0, dc1, dc2);
    var dd0: f64 = 1753088.0;
    var dd1: f64 = 0.1044921875;
    var dd2: f64 = 1753088.0;
    io.printf("%f\n%f\n%f\n\n", dd0, dd1, dd2);
    io.printf("\n");
    var la0: f64 = 3424.0;
    var la1: f64 = 0.0002040863037109375;
    var la2: f64 = 3424.0;
    io.printf("%f\n%f\n%f\n\n", la0, la1, la2);
    var lb0: f64 = 1756112.0;
    var lb1: f64 = 0.10467243194580078;
    var lb2: f64 = 1756112.0;
    io.printf("%f\n%f\n%f\n\n", lb0, lb1, lb2);
    var lc0: f64 = 1753088.0;
    var lc1: f64 = 0.1044921875;
    var lc2: f64 = 1753088.0;
    io.printf("%f\n%f\n%f\n\n", lc0, lc1, lc2);
    var ld0: f64 = 1753088.0;
    var ld1: f64 = 0.1044921875;
    var ld2: f64 = 1753088.0;
    io.printf("%f\n%f\n%f\n\n", ld0, ld1, ld2);
    return 0;
}
