use region = include(std/arena.sc);

struct Node {
    val: i32,
}

fn main() -> i32 {
    var arena = region.Arena.new(4096);
    const n1 = arena.alloc(Node { val: 10 });
    const n2 = arena.alloc(Node { val: 32 });
    const total = n1.val + n2.val;
    arena.reset();
    return total;
}