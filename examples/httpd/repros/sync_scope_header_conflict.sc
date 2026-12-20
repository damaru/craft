// Repro: using `scope` together with generic std/sync/atomic operations in the
// same unit emits conflicting C prototypes (sc_chan_*/sc_atomic_* declared
// with `void *` vs safec_thread.h's sc_chan_t*/sc_atomic*_t*). Build fails
// with E405: conflicting types for 'sc_chan_new' etc.
use sync = include(std/sync.sc);
use atomic = include(std/atomic.sc);
use io = include(std/io.sc);
fn main() -> i32 {
    const ch = sync.Channel(u32).new(1);
    const a: atomic.Atomic(u32) = atomic.Atomic(u32).new(0);
    scope {
        const t = start work();
        const _ = t.join();
    }
    const _ = ch;
    const _ = a;
    return 0;
}
fn work() -> i32 { return 1; }
