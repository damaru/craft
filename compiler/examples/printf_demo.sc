use io = cinclude("stdio.h");

// SafeC printf demo: strings, integers, floats, chars, loops, recursion.
// Build and run:
//   safec build examples/printf_demo.sc -o /tmp/printf_demo && /tmp/printf_demo

fn fib(n: i32) -> i32 {
    if n < 2 { return n; }
    return fib(n - 1) + fib(n - 2);
}

fn main() -> i32 {
    const who: str = "safec";
    io.printf("hello, %s!\n", who);

    const a: i32 = 3;
    const b: i32 = 4;
    io.printf("i32 : %d + %d = %d\n", a, b, a + b);

    const u: u8 = 200;
    const w: u8 = 100;
    io.printf("u8  : %d + %d = %d (wraps at 256)\n", u, w, u + w);

    const f: f64 = 3.5;
    io.printf("f64 : %.2f * 2 = %.2f\n", f, f * 2.0);

    const c: char = 'A';
    io.printf("char: 'A' = %d\n", c);

    io.printf("fib : fib(10) = %d\n", fib(10));

    var i: i32 = 1;
    var total: i32 = 0;
    while i <= 5 {
        total = total + i;
        io.printf("loop: i = %d, total = %d\n", i, total);
        i = i + 1;
    }

    return 0;
}
