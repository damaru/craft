// cat.sc: a pointer-heavy implementation of Unix `cat` in SafeC.
//
// Illustration of the language as specified in spec/language.md and its
// companions (syntax: spec/grammar.md). Not compiled yet. It uses raw C strings
// on purpose; a program that wants checked text would wrap each argument with
// `unsafe { CStr.from_ptr(...) }` (spec/memory.md §4a, Q129).


const BUF_SIZE: usize = 4096;

// A chunk owns its bytes inline; the array length is part of its type.
struct Chunk {
    data: [BUF_SIZE]u8,
}

// ---- foreign functions: every call is unsafe ------------------------------
// <fcntl.h> is read with cinclude: it declares open and supplies O_RDONLY as a
// typed constant (spec §3.3, Q65, Q67). The other three are POSIX names
// declared by hand.
cinclude(fcntl.h);

// Each declaration states the real C prototype with C-ABI integer types, and size_t as usize (spec §13.2, §13.3, Q64, Q66, Q69):
//   ssize_t read(int, void *, size_t);   ssize_t write(int, const void *, size_t);
//   int close(int);
// Calls convert SafeC values to these types explicitly with `as`.
unsafe fn read(fd: c_int, buf: ptr void, n: usize) -> c_ssize;
unsafe fn write(fd: c_int, buf: ptr const void, n: usize) -> c_ssize;
unsafe fn close(fd: c_int) -> c_int;

// ---- heap chunk: one owner, moved and freed exactly once -------------------
fn make_chunk() -> own(Chunk) {
    const c: own(Chunk) = alloc_zeroed(Chunk);
    return c;
}

fn free_chunk(c: own(Chunk)) -> void {
    free(c);
}

// ---- a view of the first n bytes; the slice cannot outlive the chunk -------
fn filled(a: lifetime, chunk: ref(a, Chunk), n: usize) -> slice(a, u8) {
    return chunk.data[0..n];
}

// ---- write a whole slice to fd, looping over short writes ------------------
fn write_all(fd: i32, data: []u8) -> i64 {
    const total: usize = data.len;
    var done: usize = 0;
    while done < total {
        var got: i64 = 0;
        unsafe {
            got = write(fd as c_int, (raw_ptr(data) + done) as ptr const void,
                        total - done) as i64;
        }
        match got {
            -1 => { return -1; }
            0  => { return done as i64; }
            default => { done = done + (got as usize); }
        }
    }
    return done as i64;
}

// ---- copy one descriptor to stdout, reusing one chunk ----------------------
fn copy_fd(fd: i32, chunk: mut(Chunk)) -> bool {
    var ok: bool = true;
    var running: bool = true;
    while running {
        var n: i64 = 0;
        unsafe {
            n = read(fd as c_int, raw_ptr(chunk.data) as ptr void, BUF_SIZE) as i64;
        }
        match n {
            0  => { running = false; }
            -1 => { ok = false; running = false; }
            default => {
                const view: []u8 = filled(&chunk, n as usize);
                if write_all(1, view) < 0 {
                    ok = false;
                    running = false;
                }
            }
        }
    }
    return ok;
}

// ---- small wrappers keep unsafe calls out of the main logic ----------------
fn open_file(path: ptr u8) -> i32 {
    unsafe { return open(path as ptr const c_char, O_RDONLY) as i32; }
}

fn close_file(fd: i32) -> void {
    unsafe { close(fd as c_int); }
}

// Error text written to fd 2 by report(): "cat: " and a newline.
const PREFIX: [5]u8 = [5]u8{99, 97, 116, 58, 32};
const NL: [1]u8 = [1]u8{10};

// Length of a NUL-terminated byte string.
fn cstr_len(s: ptr u8) -> usize {
    var n: usize = 0;
    unsafe {
        while *(s + n) != 0 {
            n = n + 1;
        }
    }
    return n;
}

// Writes "cat: NAME\n" to fd 2. The reason is not included; it would be read with
// the libsafec errno() wrapper (spec §13.4), since cinclude does not translate errno.
fn report(name: ptr u8) -> void {
    unsafe {
        write(2 as c_int, raw_ptr(PREFIX) as ptr const void, 5);
        write(2 as c_int, name as ptr const void, cstr_len(name));
        write(2 as c_int, raw_ptr(NL) as ptr const void, 1);
    }
}

// `-` names standard input.
fn is_dash(s: ptr u8) -> bool {
    var dash: bool = false;
    unsafe {
        if *s == 45 && *(s + 1) == 0 {
            dash = true;
        }
    }
    return dash;
}

// ---- cat: the entry point ---------------------------------------------------
// With no arguments cat copies standard input. Each argument names a file.
// Every path reaches the single return, so the chunk is freed exactly once.
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var c: own(Chunk) = make_chunk();
    var status: i32 = 0;

    if argc <= 1 {
        if !copy_fd(0, ^c) {
            status = 1;
        }
    } else {
        var i: u64 = 1;
        while i < (argc as u64) {
            const name: ptr u8 = argv[i];
            if is_dash(name) {
                if !copy_fd(0, ^c) {
                    status = 1;
                }
            } else {
                const fd: i32 = open_file(name);
                match fd {
                    -1 => {
                        report(name);
                        status = 1;
                    }
                    default => {
                        if !copy_fd(fd, ^c) {
                            status = 1;
                        }
                        close_file(fd);
                    }
                }
            }
            i = i + 1;
        }
    }

    free_chunk(c);
    return status;
}
