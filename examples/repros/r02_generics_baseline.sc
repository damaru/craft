// r02_generics_baseline.sc — the CONTRAST case for bugs #1/#2 (see ../BUGS.md).
//
// This exercises the same shapes the stdlib uses — a generic `mut(W)` parameter,
// a `where`-clause constraint, and a requirement-dispatched call — and it BUILDS
// clean:
//
//   safec build examples/repros/r02_generics_baseline.sc -o /tmp/r02   (exit 0)
//
// So bugs #1/#2 are NOT fundamental generics-inference gaps; they are specific to
// the stdlib modules (std/fmt.sc, std/rw.sc Writer satisfaction, std/io.sc).
// Morph this file toward the stdlib shape (add a lifetime param / `str` arg /
// Writer-style satisfaction) to pinpoint the exact lowering gap.

pub requirement Writ(A: type) { fn wr(self: ^A, b: []u8) -> i32; }
pub requirement Show(T: type) { fn show(self: &T) -> i32; }

fn use_it(W: type, w: mut(W), n: i32) -> i32 where Writ(W) { return n; }
fn render(T: type, v: &T) -> i32 where Show(T) { return v.show(); }

struct Sink { }
fn sink_wr(self: ^Sink, b: []u8) -> i32 { return 0; }
satisfy Writ(Sink) { const wr = sink_wr; }

struct P { x: i32 }
fn p_show(self: &P) -> i32 { return self.x; }
satisfy Show(P) { const show = p_show; }

fn main() -> i32 {
    var s: Sink = Sink { };
    const p: P = P { x: 7 };
    return use_it(^s, 1) + render(&p);
}