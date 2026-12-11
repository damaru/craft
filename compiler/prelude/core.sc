// SafeC prelude: the names every unit can use without importing.
// This skeleton declares the well-known types, requirements and builtins;
// method sets and full signatures grow with later milestones.

pub enum Option(T: type) {
    None,
    Some(T),
}

pub enum Result(T: type, E: type) {
    Ok(T),
    Err(E),
}

pub struct Cancelled;
pub struct token;

pub struct Task(s: lifetime, R: type);

pub requirement Copy(T: type) { }
pub requirement Zeroable(T: type) { }
pub requirement Eq(T: type) where PartialEq(T) { }
pub requirement PartialEq(T: type) { }
pub requirement Ord(T: type) where Eq(T), PartialOrd(T) { }
pub requirement PartialOrd(T: type) where PartialEq(T) { }
pub requirement Iterator(I: type, T: type) { }
pub requirement IntoIterator(C: type, I: type) { }
pub requirement Hash(T: type) { }
pub requirement Send(T: type) { }
pub requirement Sync(T: type) { }
pub requirement Drop(T: type) { }
pub requirement Deref(T: type) { }
pub requirement DerefMut(T: type) { }
pub requirement Index(T: type) { }
pub requirement IndexMut(T: type) { }
pub requirement AsSlice(T: type) { }
pub requirement ErrorFrom(T: type, E: type) { }
pub requirement Integer(T: type) { }

pub fn box(T: type, value: T) -> own(T);
pub fn box_zeroed(T: type) -> own(T);
pub fn try_box(T: type, value: T) -> Result(own(T), T);
pub fn try_box_zeroed(T: type) -> Option(own(T));
pub fn free(T: type, p: own(T));
pub fn raw_ptr(T: type, s: ref(T)) -> ptr(T);
pub fn drop(T: type, x: own(T));
pub fn swap(T: type, a: mut(T), b: mut(T));
pub fn replace(T: type, dst: mut(T), v: T) -> T;
pub fn take(T: type, dst: mut(Option(T))) -> Option(T);
pub fn unbox(T: type, p: own(T)) -> T;
pub fn volatile_read(T: type, p: ptr(T)) -> T;
pub fn volatile_write(T: type, p: ptr(T), v: T);
pub fn trap(msg: str);
pub fn error(msg: str) diverges;
pub fn eval(t: token) -> token;
pub fn file() -> str;
pub fn line() -> u32;
pub fn unreachable() diverges;
pub fn sleep(dur: u64) -> Result((), Cancelled);
pub fn checkpoint() -> Result((), Cancelled);
pub fn get_unchecked(T: type, s: ref(T), i: usize) -> ref(T);
pub fn get_unchecked_mut(T: type, s: mut(T), i: usize) -> mut(T);
