// q: Q57
// std/Vec(T) carries explicit Send/Sync satisfactions conditional on T, and
// String/CString are Send/Sync through their Vec(u8) buffer.
use text = include(std/str.sc);
use vec = include(std/vec.sc);

fn need_send(T: type) -> void where Send(T) { }
fn need_sync(T: type) -> void where Sync(T) { }

fn main() -> i32 {
    need_send(vec.Vec(u8));
    need_sync(vec.Vec(u8));
    need_send(text.String);
    need_sync(text.String);
    need_send(text.CString);
    need_sync(text.CString);
    return 0;
}
