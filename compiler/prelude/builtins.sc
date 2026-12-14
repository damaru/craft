// SafeC prelude, unit 3 of 9: the builtin functions of language §13.1.
//
// Every row of the §13.1 table is here as an intrinsic declaration, with the
// signature the table gives it; a bodiless `fn` in a compiler-provided unit is
// an intrinsic the compiler binds by unit and name (language §3.1, Q147,
// rules.md B.9).  `pub` because a builtin is a prelude name of every unit
// (Q86); the reference to §11.2, §11.4, §14.4 or §10.3 after each group is the
// section that defines its behaviour.
//
// `gc.new` and friends are associated functions of the builtin type
// constructor `gc` (language §6.7, Q166); `.len` is a field of slices, arrays
// and str, not a name, so it is not declared here.

// ---- Allocation (language §11.2) ----
//
// box aborts on allocation failure, try_box returns the value back in the
// Err arm; box_zeroed and try_box_zeroed need Zeroable(T) (§6.1).
pub fn box(T: type, value: T) -> own(T);
pub fn box_zeroed(T: type) -> own(T) where Zeroable(T);
pub fn try_box(T: type, value: T) -> Result(own(T), T);
pub fn try_box_zeroed(T: type) -> Option(own(T)) where Zeroable(T);

// Releases the allocation of an own(T) (§10.3); for a GC-carrying T it is the
// GC binding's traced release (§11.4).
pub fn free(T: type, p: own(T));

// ---- Garbage-collected allocation (language §11.4) ----
//
// T must contain no owner; gc.from_box moves the T out of the allocation and
// consumes p.
pub fn gc.new(T: type, value: T) -> gc(T);
pub fn gc.zeroed(T: type) -> gc(T) where Zeroable(T);
pub fn gc.try_new(T: type, value: T) -> Result(gc(T), T);
pub fn gc.from_box(T: type, p: own(T)) -> gc(T);

// ---- Places and owners (language §13.1, §9.8, §10.3, Q78) ----

// The raw pointer to the first element of a slice, array or str; the argument
// is taken as a place (a temporary array is E306).
pub fn raw_ptr(T: type, s: ref(T)) -> ptr(T);

// Consumes an owner and releases it here.  Writing T.drop(...) or x.drop() is
// an error: the drop operation of the Drop satisfaction is never called by
// name (§9.8).
pub fn drop(T: type, x: own(T));

pub fn swap(T: type, a: mut(T), b: mut(T));
pub fn replace(T: type, dst: mut(T), v: T) -> T;
pub fn take(T: type, dst: mut(Option(T))) -> Option(T);

// Moves the T out of the allocation and frees the shell without dropping it
// (generics.md §6).
pub fn unbox(T: type, p: own(T)) -> T;

// ---- volatile and unchecked access (language §13.1, §12.3) ----

pub unsafe fn volatile_read(T: type, p: ptr(T)) -> T;
pub unsafe fn volatile_write(T: type, p: ptr(T), v: T);

pub unsafe fn get_unchecked(T: type, s: ref(T), i: usize) -> ref(T);
pub unsafe fn get_unchecked_mut(T: type, s: mut(T), i: usize) -> mut(T);

// ---- Traps (language §14.4, Q86, Q160) ----

// trap is safe and diverging; its str argument is any lifetime, read once
// before abort() and never stored.  unreachable() traps with kind
// unreachable; it is checked at run time, never assumed.
pub fn trap(msg: str);
pub fn unreachable() diverges;

// ---- Cancellable operations of the calling task (language §13.1, Q142) ----
//
// dur is milliseconds; #142's type is Result(void, Cancelled) because void may
// be a generic type argument (Q126).  sleep needs a binding with a clock
// (SC_HAS_CLOCK, E200).  The task-handle operations are the Task methods in
// prelude/core.sc.
pub fn sleep(dur: u64) -> Result(void, Cancelled);
pub fn checkpoint() -> Result(void, Cancelled);
