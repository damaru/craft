// Runtime test for std/sync: Mutex guard lifecycle, unlock and Condvar notify.
use s = include(std/sync.sc);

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

    var cv = s.Condvar.new();
    cv.notify_one();
    cv.notify_all();
    drop(cv);

    var rw: s.RwLock(i32) = s.RwLock.new(99);
    const rg = rw.read() or else { return 5; };
    match rw.try_write() { Some(_) => { return 6; } None => { } }
    drop(rg);

    const wg = rw.write() or else { return 7; };
    drop(wg);
    return 0;
}
