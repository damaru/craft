use io = include("std/io.sc");

pub struct TraceGuard {
    tag: str(static),
}

fn trace_drop(self: ^TraceGuard) -> void {
    io.println(self.tag);
}

satisfy Drop(TraceGuard) {
    const drop = trace_drop;
}

fn main() -> i32 {
    const g = TraceGuard { tag: "leaving main" };
    return 0;
}