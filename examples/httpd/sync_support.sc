// sync_support.sc: concrete wrappers over std/sync and std/atomic.
// Kept in a non-scope unit: SafeC monomorphises generic std/sync/atomic
// operations into the calling unit, and the emitted extern prototypes for
// sc_chan_*/sc_atomic_* conflict with safec_thread.h in a unit that also
// lowers `scope`. Non-generic wrappers keep the scope unit clean.
// 100% safe SafeC.
use sync = include(std/sync.sc);
use atomic = include(std/atomic.sc);
use net = include(std/net.sc);

pub struct StreamQ {
    ch: sync.Channel(Option(net.TcpStream)),
}

pub fn StreamQ.make(cap: usize) -> StreamQ {
    return StreamQ { ch: sync.Channel(Option(net.TcpStream)).new(cap) };
}

pub fn StreamQ.send(self: &StreamQ, v: Option(net.TcpStream)) -> Result(void, sync.SendErr(Option(net.TcpStream))) {
    return self.ch.send(v);
}

pub fn StreamQ.recv(self: &StreamQ) -> Result(Option(net.TcpStream), sync.RecvErr) {
    return self.ch.recv();
}

pub fn StreamQ.close(self: &StreamQ) -> void {
    self.ch.close();
}

pub struct CounterU64 {
    a: atomic.Atomic(u64),
}

pub fn CounterU64.make(v: u64) -> CounterU64 {
    return CounterU64 { a: atomic.Atomic(u64).new(v) };
}

pub fn CounterU64.add(self: &CounterU64, d: u64) -> u64 {
    return self.a.fetch_add(d, atomic.Ordering.Relaxed);
}

pub fn CounterU64.sub(self: &CounterU64, d: u64) -> u64 {
    return self.a.fetch_sub(d, atomic.Ordering.Relaxed);
}

pub fn CounterU64.read(self: &CounterU64) -> u64 {
    return self.a.load(atomic.Ordering.Relaxed);
}

pub fn CounterU64.write(self: &CounterU64, v: u64) -> void {
    self.a.store(v, atomic.Ordering.Relaxed);
}

pub struct FlagU32 {
    a: atomic.Atomic(u32),
}

pub fn FlagU32.make(v: u32) -> FlagU32 {
    return FlagU32 { a: atomic.Atomic(u32).new(v) };
}

pub fn FlagU32.read(self: &FlagU32) -> u32 {
    return self.a.load(atomic.Ordering.Acquire);
}

pub fn FlagU32.write(self: &FlagU32, v: u32) -> void {
    self.a.store(v, atomic.Ordering.Release);
}

pub fn FlagU32.cas_set(self: &FlagU32, expected: u32, desired: u32) -> bool {
    match self.a.cas(expected, desired, atomic.Ordering.AcqRel, atomic.Ordering.Acquire) {
        Ok(_) => { return true; }
        Err(_) => { return false; }
    }
}

pub struct MutexState {
    m: sync.Mutex(u32),
}

pub fn MutexState.make(v: u32) -> MutexState {
    return MutexState { m: sync.Mutex(u32).new(v) };
}

pub fn MutexState.bump(self: &MutexState, d: u32) -> u32 {
    var g = match self.m.lock() {
        Ok(v) => { v }
        Err(_) => { return 0; }
    };
    const next: u32 = *g + d;
    *g = next;
    return next;
}

pub fn MutexState.read(self: &MutexState) -> u32 {
    const g = match self.m.lock() {
        Ok(v) => { v }
        Err(_) => { return 0; }
    };
    return *g;
}
