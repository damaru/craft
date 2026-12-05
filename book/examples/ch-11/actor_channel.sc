use sync = include(std/sync.sc);
use atomic = include(std/atomic.sc);

enum Msg {
    Add(i32),
    Stop,
}

fn worker(ch: ref(sync.Channel(Msg)), out: ref(atomic.Atomic(i32))) -> void {
    var acc: i32 = 0;
    while true {
        select {
            r = ch.recv() => {
                match r {
                    Ok(Msg.Add(n)) => { acc += n; }
                    Ok(Msg.Stop) => { break; }
                    Err(_) => { break; }
                }
            }
            cancelled => { break; }
        }
    }
    out.store(acc, atomic.Ordering.Release);
}

fn main() -> i32 {
    const ch = sync.Channel(Msg).new(8);
    const out = atomic.Atomic(i32).new(0);
    scope {
        const w = start worker(&ch, &out);
        ch.send(Msg.Add(12));
        ch.send(Msg.Add(30));
        ch.send(Msg.Stop);
        w.join();
    }
    return out.load(atomic.Ordering.Acquire);
}