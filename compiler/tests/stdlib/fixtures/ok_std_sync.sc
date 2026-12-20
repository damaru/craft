// Runtime test for std/sync: Mutex values, guard lifecycle, unlock, Condvar,
// RwLock read/write guards, and a buffered Channel.
use s = include(std/sync.sc);
use io = cinclude("stdio.h");

pub fn main() -> i32 {
    var m: s.Mutex(i32) = s.Mutex.new(10);
    var g = m.lock() or else { return 1; };
    match m.try_lock() { Some(_) => { return 2; } None => { } }
    s.MutexGuard.unlock(g);

    var g2 = m.lock_nc();
    match m.try_lock() { Some(_) => { return 3; } None => { } }
    drop(g2);

    const g3 = m.try_lock() or else { return 4; };
    drop(g3);
    const g4 = m.lock() or else { return 5; };
    drop(g4);

    var cv = s.Condvar.new();
    cv.notify_one();
    cv.notify_all();
    drop(cv);

    var rw: s.RwLock(i32) = s.RwLock.new(99);
    const rg = rw.read() or else { return 10; };
    match rw.try_write() { Some(_) => { return 11; } None => { } }
    drop(rg);

    const wg = rw.write() or else { return 12; };
    match rw.try_read() { Some(_) => { return 13; } None => { } }
    drop(wg);
    const rg2 = rw.read() or else { return 14; };
    drop(rg2);

    const ch = s.Channel(u32).new(2);
    if ch.capacity() != 2 { return 18; }
    match ch.send(5) { Ok(_) => { } Err(_) => { return 19; } }
    match ch.send(7) { Ok(_) => { } Err(_) => { return 20; } }
    var first: u32 = 0;
    match ch.try_recv() { Ok(v) => { first = v; } Err(_) => { return 21; } }
    if first != 5 { return 18; }
    var second: u32 = 0;
    match ch.recv() { Ok(v) => { second = v; } Err(_) => { return 19; } }
    if second != 7 { return 20; }
    ch.close();
    match ch.recv() {
        Ok(_) => { return 21; }
        Err(e) => { match e { s.RecvErr.Closed => { } default => { return 22; } } }
    }
    const cap_out: usize = ch.capacity();
    drop(ch);
    unsafe { io.printf("sync ok %zu %u %u\n", cap_out, first, second); }
    return 0;
}
