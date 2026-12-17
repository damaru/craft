// source: refs/tinycc/tests/tests2/121_struct_return.c
// tags: portable c89 needs-libc
// run: 0 1 2 3 1234 2345
// run: 29
// c-note: C fn test is renamed test_a (test is a reserved
// c-note: word in SafeC).
use io = cinclude("stdio.h");
struct Node { data: [4]i32, d1: f64, d2: f64 }
struct A { a: i32, b: i32, c: i32 }
fn init(var self: Node) -> Node {
    self.data[0] = 0;
    self.data[1] = 1;
    self.data[2] = 2;
    self.data[3] = 3;
    self.d1 = 1234.0;
    self.d2 = 2345.0;
    return self;
}
fn dummy(data: Node) -> void {
}
fn print_data(data: Node) -> void {
    io.printf("%d %d %d %d %g %g\n", data.data[0], data.data[1], data.data[2], data.data[3], data.d1, data.d2);
}
fn test_a() -> A {
    var arr: [30]A = [A { a: 0, b: 0, c: 0 }, ..];
    for (var i: i32 = 0; i < 30; i += 1) {
        arr[i].b = i;
    }
    return arr[29];
}
fn main() -> i32 {
    var data: Node = Node { data: [0, 0, 0, 0], d1: 0.0, d2: 0.0 };
    var a: A = A { a: 0, b: 0, c: 0 };
    dummy(data);
    data = init(data);
    print_data(data);
    a = test_a();
    io.printf("%d\n", a.b);
    return 0;
}
