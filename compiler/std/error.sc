// std/error: the `Error` requirement and `errno` (spec/lib/error.md).
//
// `Error` is a library requirement, not a prelude one: no language mechanism
// uses it (`?` uses the prelude `ErrFrom`).  `Errno` is the typed form of the
// calling thread's C `errno`; `errno()` and `set_errno` are the safe wrappers
// over the libsafec shim `sc_errno_get`/`sc_errno_set` (spec/language.md
// §13.4).  C `errno` is a macro and cannot be named from SafeC, so the shim
// in compiler/runtime/safec_platform.{c,h} evaluates it in C.
//
// The `errno` codes are the C99 values of the platform (ISS-695): there is no
// target capability or C-macro probe that exposes EDOM, ERANGE and EILSEQ to
// SafeC yet, so the Linux/macOS values (also the BSD ones) are written out.
// `Errno.message` returns the four static strings of the spec and never calls
// `strerror` or allocates.

pub requirement Error(T: type) {
    fn message(a: lifetime, self: ref(a, T)) -> str(a);
}

pub struct Errno {
    pub code: c_int,
}

extern "C" {
    fn sc_errno_get() -> c_int;
    fn sc_errno_set(v: c_int) -> void;
}

// C99 errno codes of the hosted targets (Linux and macOS/BSD agree; ISS-695).
const ERRNO_EDOM: c_int = 33;
const ERRNO_ERANGE: c_int = 34;
const ERRNO_EILSEQ: c_int = 84;

pub fn errno() -> c_int {
    unsafe {
        return sc_errno_get();
    }
}

pub fn set_errno(v: c_int) -> void {
    unsafe {
        sc_errno_set(v);
    }
}

pub fn Errno.current() -> Errno {
    return Errno { code: errno() };
}

pub fn Errno.message(a: lifetime, self: ref(a, Errno)) -> str(a) {
    if self.code == 0 {
        return "no error";
    }
    if self.code == ERRNO_EDOM {
        return "domain error";
    }
    if self.code == ERRNO_ERANGE {
        return "result out of range";
    }
    if self.code == ERRNO_EILSEQ {
        return "illegal byte sequence";
    }
    return "system error";
}

// Cancelled is a prelude type, so its `Error` satisfaction is written here
// (spec/lib/error.md §Requirements, rules.md H.3 place 1).
pub fn cancelled_message(a: lifetime, self: ref(a, Cancelled)) -> str(a) {
    return "cancelled";
}

satisfy Error(Cancelled) { const message = cancelled_message; }

satisfy Error(Errno) { const message = Errno.message; }

// `Error(own(T))` forwards to the pointee (L-error-4).  It has no head type,
// so it is legal only in the unit that declares `Error`.
pub fn own_message(T: type, a: lifetime, self: ref(a, own(T))) -> str(a) where Error(T) {
    return Error.message(&**self);
}

satisfy(T: type) Error(own(T)) where Error(T) { const message = own_message; }
