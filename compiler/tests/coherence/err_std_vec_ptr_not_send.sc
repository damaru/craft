// q: Q57
// The explicit Send(Vec(T)) satisfaction requires Send(T); a raw pointer is
// neither Send nor Sync, so Vec(ptr(void)) is not Send.
// expect: E505 line 10
use vec = include(std/vec.sc);

fn need_send(T: type) -> void where Send(T) { }

fn main() -> i32 {
    need_send(vec.Vec(ptr(void)));
    return 0;
}
