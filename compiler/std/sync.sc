// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// This file MUST be reviewed, audited (especially opaque sc_mutex_t/sc_rwlock_t/
// sc_cond_t storage sizes, Condvar mutex binding, and Channel ownership transfer),
// and runtime-tested under TSan once M8/M9 thread bindings land.
//
// Spec:         spec/lib/sync.md, spec/concurrency.md §5, spec/bindings.md §2
// Bindings:     thread binding (`sc_mutex_*`, `sc_rwlock_*`, `sc_cond_*`, `sc_chan_*`)
// Revisit for:  M8/M9 thread binding + TSan tests; M7 note on E513 interior mutability.
//
// REVISIT-M7-RULES:
//   - Mutex.lock_nc / RwLock.*_nc: unchecked caller obligation not to perform
//     cancellable waits while holding the guard.
//   - Condvar: permanently bound to first Mutex (mismatch traps); wait
//     re-acquires non-cancellably.
//   - RwLock: writer-preference, non-reentrant reads.
//   - Per spec/rules.md §C.5 (E513): sync primitives are excluded from `by proof`.
// ============================================================================

use error = include(std/error.sc);

extern "C" {
    type sc_mutex_t;
    type sc_rwlock_t;
    type sc_cond_t;
    type sc_chan_t;

    fn sc_mutex_lock(m: ptr sc_mutex_t) -> c_int;
    fn sc_mutex_lock_nc(m: ptr sc_mutex_t) -> c_int;
    fn sc_mutex_trylock(m: ptr sc_mutex_t) -> c_int;
    fn sc_mutex_unlock(m: ptr sc_mutex_t) -> void;
    fn sc_mutex_destroy(m: ptr sc_mutex_t) -> void;

    fn sc_rwlock_read(l: ptr sc_rwlock_t) -> c_int;
    fn sc_rwlock_read_nc(l: ptr sc_rwlock_t) -> c_int;
    fn sc_rwlock_try_read(l: ptr sc_rwlock_t) -> c_int;
    fn sc_rwlock_write(l: ptr sc_rwlock_t) -> c_int;
    fn sc_rwlock_write_nc(l: ptr sc_rwlock_t) -> c_int;
    fn sc_rwlock_try_write(l: ptr sc_rwlock_t) -> c_int;
    fn sc_rwlock_read_unlock(l: ptr sc_rwlock_t) -> void;
    fn sc_rwlock_write_unlock(l: ptr sc_rwlock_t) -> void;
    fn sc_rwlock_destroy(l: ptr sc_rwlock_t) -> void;

    fn sc_cond_wait(c: ptr sc_cond_t, m: ptr sc_mutex_t) -> c_int;
    fn sc_cond_wait_timeout(c: ptr sc_cond_t, m: ptr sc_mutex_t, ms: u64) -> c_int;
    fn sc_cond_notify_one(c: ptr sc_cond_t) -> void;
    fn sc_cond_notify_all(c: ptr sc_cond_t) -> void;
    fn sc_cond_destroy(c: ptr sc_cond_t) -> void;

    fn sc_chan_new(out: ptr ptr sc_chan_t, elem_size: usize, elem_align: usize, cap: usize) -> c_int;
    fn sc_rt_alloc(n: usize, esz: usize) -> ptr void;
    fn sc_rt_free(p: ptr void) -> void;
    fn sc_chan_send(ch: ptr sc_chan_t, src: ptr const void) -> c_int;
    fn sc_chan_recv(ch: ptr sc_chan_t, dst: ptr void) -> c_int;
    fn sc_chan_try_recv(ch: ptr sc_chan_t, dst: ptr void) -> c_int;
    fn sc_chan_close(ch: ptr sc_chan_t) -> void;
    fn sc_chan_free(ch: ptr sc_chan_t) -> void;
}

pub enum SendErr(T: type) {
    Closed(T),
    Cancelled(T),
}

pub enum RecvErr {
    Closed,
    Cancelled,
}

pub enum TryRecvErr {
    Empty,
    Closed,
}

pub fn RecvErr.message(a: lifetime, self: ref(a, RecvErr)) -> str(a) {
    match *self {
        RecvErr.Closed    => { return "channel closed"; }
        RecvErr.Cancelled => { return "cancelled"; }
    }
}

satisfy error.Error(RecvErr) {
    const message = RecvErr.message;
}

// ---- Mutex(T) ----

pub struct Mutex(T: type) {
    lock_buf: [12]u64,
    value: Option(T),
}

pub struct MutexGuard(a: lifetime, T: type) {
    m: ref(a, Mutex(T)),
}

pub fn Mutex(T: type).new(val: T) -> Mutex(T) {
    var b: [12]u64;
    return Mutex { lock_buf: b, value: Some(val) };
}

pub fn Mutex(T: type).lock(a: lifetime, self: ref(a, Mutex(T))) -> Result(MutexGuard(a, T), Cancelled) {
    unsafe {
        const rc: c_int = sc_mutex_lock((&self.lock_buf as ptr const [12]u64) as ptr sc_mutex_t);
        if rc != 0 { return Err(Cancelled {}); }
    }
    return Ok(MutexGuard { m: self });
}

pub fn Mutex(T: type).lock_nc(a: lifetime, self: ref(a, Mutex(T))) -> MutexGuard(a, T) {
    unsafe { const _ = sc_mutex_lock_nc((&self.lock_buf as ptr const [12]u64) as ptr sc_mutex_t); }
    return MutexGuard { m: self };
}

pub fn Mutex(T: type).try_lock(a: lifetime, self: ref(a, Mutex(T))) -> Option(MutexGuard(a, T)) {
    unsafe {
        if sc_mutex_trylock((&self.lock_buf as ptr const [12]u64) as ptr sc_mutex_t) == 0 {
            return Some(MutexGuard { m: self });
        }
    }
    return None;
}

pub fn Mutex(T: type).inner_mut(a: lifetime, self: mut(a, Mutex(T))) -> mut(a, T) {
    match ^self.value {
        Option.Some(v) => { return v; }
        Option.None => { trap("Mutex.inner_mut: no value"); }
    }
}

pub fn Mutex(T: type).into_inner(self: Mutex(T)) -> T {
    var m: Mutex(T) = self;
    const opt: Option(T) = take(^m.value);
    match opt {
        Option.Some(v) => { return v; }
        Option.None => { trap("Mutex.into_inner: no value"); }
    }
}

pub fn mutex_drop(T: type, self: ^Mutex(T)) -> void {
    unsafe { sc_mutex_destroy((&self.lock_buf as ptr const [12]u64) as ptr sc_mutex_t); }
}

satisfy(T: type) Drop(Mutex(T)) { const drop = mutex_drop; }

pub fn mutex_guard_drop(a: lifetime, T: type, self: ^MutexGuard(a, T)) -> void {
    unsafe { sc_mutex_unlock((&self.m.lock_buf as ptr const [12]u64) as ptr sc_mutex_t); }
}

satisfy(a: lifetime, T: type) Drop(MutexGuard(a, T)) { const drop = mutex_guard_drop; }

pub fn MutexGuard(a: lifetime, T: type).deref(b: lifetime, g: ref(b, MutexGuard(a, T))) -> ref(b, T) {
    match &g.m.value {
        Option.Some(v) => { return v; }
        Option.None => { trap("MutexGuard.deref: no value"); }
    }
}

pub fn MutexGuard(a: lifetime, T: type).deref_mut(b: lifetime, g: mut(b, MutexGuard(a, T))) -> mut(b, T) {
    match &g.m.value {
        Option.Some(v) => {
            unsafe {
                const p: ptr T = (v as ptr const T) as ptr T;
                return ^*p;
            }
        }
        Option.None => { trap("MutexGuard.deref_mut: no value"); }
    }
}

satisfy(a: lifetime, T: type) Deref(MutexGuard(a, T), T) { const deref = MutexGuard.deref; }
satisfy(a: lifetime, T: type) DerefMut(MutexGuard(a, T), T) { const deref_mut = MutexGuard.deref_mut; }

pub fn MutexGuard(a: lifetime, T: type).unlock(g: MutexGuard(a, T)) -> void {
    drop(g);
}

unsafe satisfy(T: type) Send(Mutex(T)) where Send(T) {}
unsafe satisfy(T: type) Sync(Mutex(T)) where Send(T) {}

// ---- RwLock(T) ----

pub struct RwLock(T: type) {
    lock_buf: [24]u64,
    value: Option(T),
}

pub struct ReadGuard(a: lifetime, T: type) {
    l: ref(a, RwLock(T)),
}

pub struct WriteGuard(a: lifetime, T: type) {
    l: ref(a, RwLock(T)),
}

pub fn RwLock(T: type).new(val: T) -> RwLock(T) {
    var b: [24]u64;
    return RwLock { lock_buf: b, value: Some(val) };
}

pub fn RwLock(T: type).read(a: lifetime, self: ref(a, RwLock(T))) -> Result(ReadGuard(a, T), Cancelled) {
    unsafe {
        if sc_rwlock_read((&self.lock_buf as ptr const [24]u64) as ptr sc_rwlock_t) != 0 {
            return Err(Cancelled {});
        }
    }
    return Ok(ReadGuard { l: self });
}

pub fn RwLock(T: type).read_nc(a: lifetime, self: ref(a, RwLock(T))) -> ReadGuard(a, T) {
    unsafe { const _ = sc_rwlock_read_nc((&self.lock_buf as ptr const [24]u64) as ptr sc_rwlock_t); }
    return ReadGuard { l: self };
}

pub fn RwLock(T: type).try_read(a: lifetime, self: ref(a, RwLock(T))) -> Option(ReadGuard(a, T)) {
    unsafe {
        if sc_rwlock_try_read((&self.lock_buf as ptr const [24]u64) as ptr sc_rwlock_t) == 0 {
            return Some(ReadGuard { l: self });
        }
    }
    return None;
}

pub fn RwLock(T: type).write(a: lifetime, self: ref(a, RwLock(T))) -> Result(WriteGuard(a, T), Cancelled) {
    unsafe {
        if sc_rwlock_write((&self.lock_buf as ptr const [24]u64) as ptr sc_rwlock_t) != 0 {
            return Err(Cancelled {});
        }
    }
    return Ok(WriteGuard { l: self });
}

pub fn RwLock(T: type).write_nc(a: lifetime, self: ref(a, RwLock(T))) -> WriteGuard(a, T) {
    unsafe { const _ = sc_rwlock_write_nc((&self.lock_buf as ptr const [24]u64) as ptr sc_rwlock_t); }
    return WriteGuard { l: self };
}

pub fn RwLock(T: type).try_write(a: lifetime, self: ref(a, RwLock(T))) -> Option(WriteGuard(a, T)) {
    unsafe {
        if sc_rwlock_try_write((&self.lock_buf as ptr const [24]u64) as ptr sc_rwlock_t) == 0 {
            return Some(WriteGuard { l: self });
        }
    }
    return None;
}

pub fn RwLock(T: type).into_inner(self: RwLock(T)) -> T {
    var l: RwLock(T) = self;
    const opt: Option(T) = take(^l.value);
    match opt {
        Option.Some(v) => { return v; }
        Option.None => { trap("RwLock.into_inner: no value"); }
    }
}

pub fn rwlock_drop(T: type, self: ^RwLock(T)) -> void {
    unsafe { sc_rwlock_destroy((&self.lock_buf as ptr const [24]u64) as ptr sc_rwlock_t); }
}

satisfy(T: type) Drop(RwLock(T)) { const drop = rwlock_drop; }

pub fn read_guard_drop(a: lifetime, T: type, self: ^ReadGuard(a, T)) -> void {
    unsafe { sc_rwlock_read_unlock((&self.l.lock_buf as ptr const [24]u64) as ptr sc_rwlock_t); }
}

pub fn write_guard_drop(a: lifetime, T: type, self: ^WriteGuard(a, T)) -> void {
    unsafe { sc_rwlock_write_unlock((&self.l.lock_buf as ptr const [24]u64) as ptr sc_rwlock_t); }
}

satisfy(a: lifetime, T: type) Drop(ReadGuard(a, T)) { const drop = read_guard_drop; }
satisfy(a: lifetime, T: type) Drop(WriteGuard(a, T)) { const drop = write_guard_drop; }

pub fn ReadGuard(a: lifetime, T: type).deref(b: lifetime, g: ref(b, ReadGuard(a, T))) -> ref(b, T) {
    match &g.l.value {
        Option.Some(v) => { return v; }
        Option.None => { trap("ReadGuard.deref: no value"); }
    }
}

pub fn WriteGuard(a: lifetime, T: type).deref(b: lifetime, g: ref(b, WriteGuard(a, T))) -> ref(b, T) {
    match &g.l.value {
        Option.Some(v) => { return v; }
        Option.None => { trap("WriteGuard.deref: no value"); }
    }
}

pub fn WriteGuard(a: lifetime, T: type).deref_mut(b: lifetime, g: mut(b, WriteGuard(a, T))) -> mut(b, T) {
    match &g.l.value {
        Option.Some(v) => {
            unsafe {
                const p: ptr T = (v as ptr const T) as ptr T;
                return ^*p;
            }
        }
        Option.None => { trap("WriteGuard.deref_mut: no value"); }
    }
}

satisfy(a: lifetime, T: type) Deref(ReadGuard(a, T), T) { const deref = ReadGuard.deref; }
satisfy(a: lifetime, T: type) Deref(WriteGuard(a, T), T) { const deref = WriteGuard.deref; }
satisfy(a: lifetime, T: type) DerefMut(WriteGuard(a, T), T) { const deref_mut = WriteGuard.deref_mut; }

unsafe satisfy(T: type) Send(RwLock(T)) where Send(T), Sync(T) {}
unsafe satisfy(T: type) Sync(RwLock(T)) where Send(T), Sync(T) {}

// ---- Condvar ----

pub struct Condvar {
    cond_buf: [16]u64,
}

pub fn Condvar.new() -> Condvar {
    var b: [16]u64;
    return Condvar { cond_buf: b };
}

pub fn Condvar.wait(a: lifetime, T: type, self: ref(Condvar), g: MutexGuard(a, T)) -> Result(MutexGuard(a, T), MutexGuard(a, T)) {
    unsafe {
        const rc: c_int = sc_cond_wait((&self.cond_buf as ptr const [16]u64) as ptr sc_cond_t,
                                       (&g.m.lock_buf as ptr const [12]u64) as ptr sc_mutex_t);
        if rc == 0 { return Ok(g); }
        return Err(g);
    }
}

pub fn Condvar.wait_timeout(a: lifetime, T: type, self: ref(Condvar), g: MutexGuard(a, T), ms: u64) -> Result((MutexGuard(a, T), bool), MutexGuard(a, T)) {
    unsafe {
        const rc: c_int = sc_cond_wait_timeout((&self.cond_buf as ptr const [16]u64) as ptr sc_cond_t,
                                               (&g.m.lock_buf as ptr const [12]u64) as ptr sc_mutex_t, ms);
        if rc == 0 { return Ok((g, false)); }
        if rc == 4 { return Ok((g, true)); }
        return Err(g);
    }
}

pub fn Condvar.wait_while(a: lifetime, T: type, self: ref(Condvar), g: MutexGuard(a, T), pred: (ref(T)) -> bool) -> Result(MutexGuard(a, T), MutexGuard(a, T)) {
    if !pred(&*g) {
        return Ok(g);
    }
    match self.wait(g) {
        Ok(g2) => { return self.wait_while(g2, pred); }
        Err(g2) => { return Err(g2); }
    }
}

pub fn Condvar.notify_one(self: ref(Condvar)) -> void {
    unsafe { sc_cond_notify_one((&self.cond_buf as ptr const [16]u64) as ptr sc_cond_t); }
}

pub fn Condvar.notify_all(self: ref(Condvar)) -> void {
    unsafe { sc_cond_notify_all((&self.cond_buf as ptr const [16]u64) as ptr sc_cond_t); }
}

pub fn condvar_drop(self: ^Condvar) -> void {
    unsafe { sc_cond_destroy((&self.cond_buf as ptr const [16]u64) as ptr sc_cond_t); }
}

satisfy Drop(Condvar) { const drop = condvar_drop; }
unsafe satisfy Send(Condvar) {}
unsafe satisfy Sync(Condvar) {}

// ---- Channel(T) ----

pub struct Channel(T: type) {
    raw: ptr void,
    cap_v: usize,
}

pub fn Channel(T: type).new(cap: usize) -> Channel(T) where Send(T) {
    var raw: ptr void = null;
    var rc: c_int;
    unsafe {
        rc = sc_chan_new(^raw as ptr ptr void as ptr ptr sc_chan_t, sizeof(T), alignof(T), cap);
        if rc != 0 || raw == null { trap("Channel.new: out of memory"); }
    }
    return Channel { raw: raw, cap_v: cap };
}

pub fn Channel(T: type).capacity(self: ref(Channel(T))) -> usize {
    return self.cap_v;
}

pub fn Channel(T: type).send(self: ref(Channel(T)), val: T) -> Result(void, SendErr(T)) {
    unsafe {
        const rc: c_int = sc_chan_send(self.raw as ptr sc_chan_t, (&val as ptr const T) as ptr const void);
        if rc == 0 {
            const sink: ptr T = sc_rt_alloc(1, sizeof(T)) as ptr T;
            if sink != null {
                *sink = val;
                sc_rt_free(sink as ptr void);
            }
            return Ok();
        }
        if rc == 1 { return Err(SendErr.Cancelled(val)); }
        return Err(SendErr.Closed(val));
    }
}

pub fn Channel(T: type).recv(self: ref(Channel(T))) -> Result(T, RecvErr) where Zeroable(T) {
    var out: T;
    unsafe {
        const rc: c_int = sc_chan_recv(self.raw as ptr sc_chan_t, (^out as ptr T) as ptr void);
        if rc == 0 { return Ok(out); }
        if rc == 1 { return Err(RecvErr.Cancelled); }
        return Err(RecvErr.Closed);
    }
}

pub fn Channel(T: type).try_recv(self: ref(Channel(T))) -> Result(T, TryRecvErr) where Zeroable(T) {
    var out: T;
    unsafe {
        const rc: c_int = sc_chan_try_recv(self.raw as ptr sc_chan_t, (^out as ptr T) as ptr void);
        if rc == 0 { return Ok(out); }
        if rc == 3 { return Err(TryRecvErr.Empty); }
        return Err(TryRecvErr.Closed);
    }
}

pub fn Channel(T: type).close(self: ref(Channel(T))) -> void {
    unsafe { sc_chan_close(self.raw as ptr sc_chan_t); }
}

pub fn channel_drop(T: type, self: ^Channel(T)) -> void {
    unsafe {
        if self.raw != null {
            const slot: ptr void = sc_rt_alloc(1, sizeof(T));
            if slot != null {
                const p: ptr T = slot as ptr T;
                while sc_chan_try_recv(self.raw as ptr sc_chan_t, slot) == 0 {
                    drop(*p);
                }
                sc_rt_free(slot);
            }
            sc_chan_free(self.raw as ptr sc_chan_t);
            self.raw = null;
        }
    }
}

satisfy(T: type) Drop(Channel(T)) { const drop = channel_drop; }
unsafe satisfy(T: type) Send(Channel(T)) where Send(T) {}
unsafe satisfy(T: type) Sync(Channel(T)) where Send(T) {}
