// Repro: std/String and std/Vec lack Send/Sync satisfaction although
// spec/memory.md §2 says String is Send and Sync as Vec(u8) is.
// E505: no satisfaction of Send(String) / Sync(String) / Send(Vec(u8)).
use text = include(std/str.sc);
use vec = include(std/vec.sc);
fn need_send(T: type) -> void where Send(T) { }
fn need_sync(T: type) -> void where Sync(T) { }
fn main() -> i32 {
    need_send(text.String);
    need_sync(text.String);
    need_send(vec.Vec(u8));
    return 0;
}
