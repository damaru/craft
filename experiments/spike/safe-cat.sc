// safe-cat.sc: a Unix cat in SafeC that the default build accepts (no --skip-borrow).
//
// Behaviour follows /bin/cat. With no arguments, or with `-`, standard input is copied. Every
// other argument names a file, copied in order. A file that cannot be opened is reported on
// stderr with its name, cat carries on with the rest, and the exit status is 1 if anything
// failed. Nothing calls itself: the argument list is walked with a while loop.
//
// Build: safec --emit-c examples/safe-cat.sc out.c

const BUF_SIZE: u64 = 4096;

// One heap buffer. main owns it and lends it to the copy routines with ^.
struct Chunk {
    data: [BUF_SIZE]u8,
}

// ---- foreign functions: every call is unsafe ------------------------------
unsafe fn read(fd: i32, buf: ptr u8, n: u64) -> i64;
unsafe fn write(fd: i32, buf: ptr u8, n: u64) -> i64;
unsafe fn open(path: ptr u8, flags: i32, ...) -> i32;
unsafe fn close(fd: i32) -> i32;

// ---- messages as bytes: string literals are not ptr u8 ---------------------
// "cat: "
const PREFIX: [5]u8 = [5]u8{99, 97, 116, 58, 32};
// ": cannot open"
const SUFFIX: [13]u8 = [13]u8{58, 32, 99, 97, 110, 110, 111, 116, 32, 111, 112, 101, 110};
// "\n"
const NL: [1]u8 = [1]u8{10};

// ---- heap chunk: one owner, freed exactly once by main ---------------------
fn make_chunk() -> own(Chunk) {
    const c: own(Chunk) = alloc_own(Chunk);
    return c;
}

fn free_chunk(c: own(Chunk)) -> void {
    free(c);
}

// ---- small helpers over the raw bytes --------------------------------------
// Length of a NUL-terminated byte string.
fn cstr_len(s: ptr u8) -> u64 {
    var n: u64 = 0;
    unsafe {
        while *(s + n) != 0 {
            n = n + 1;
        }
    }
    return n;
}

// True when the argument is "-".
fn is_dash(s: ptr u8) -> bool {
    var dash: bool = false;
    unsafe {
        if *s == 45 && *(s + 1) == 0 {
            dash = true;
        }
    }
    return dash;
}

// Writes n bytes from buf to fd, looping over short writes. False on error.
fn write_all(fd: i32, buf: ptr u8, n: u64) -> bool {
    var done: u64 = 0;
    while done < n {
        var got: i64 = 0;
        unsafe {
            got = write(fd, buf + done, n - done);
        }
        if got <= 0 {
            return false;
        }
        done = done + (got as u64);
    }
    return true;
}

// ---- reading -----------------------------------------------------------------
// Reads up to one chunk from fd into chunk: the count, 0 at end of file, -1 on error.
fn read_chunk(fd: i32, chunk: mut(Chunk)) -> i64 {
    var got: i64 = 0;
    unsafe {
        got = read(fd, raw_ptr(chunk.data), BUF_SIZE);
    }
    return got;
}

// Copies fd to standard output through chunk. False if a read or a write failed.
fn copy_fd(fd: i32, chunk: mut(Chunk)) -> bool {
    var ok: bool = true;
    var running: bool = true;
    while running {
        const n: i64 = read_chunk(fd, chunk);
        match n {
            0 => { running = false; }
            -1 => {
                ok = false;
                running = false;
            }
            default => {
                if !write_all(1, raw_ptr(chunk.data), n as u64) {
                    ok = false;
                    running = false;
                }
            }
        }
    }
    return ok;
}

// ---- files -------------------------------------------------------------------
// Opens path for reading. -1 on failure.
fn open_file(path: ptr u8) -> i32 {
    unsafe { return open(path, 0); }
}

fn close_file(fd: i32) -> void {
    unsafe { close(fd); }
}

// Writes "cat: NAME: cannot open" and a newline to standard error (fd 2).
fn report(name: ptr u8) -> void {
    unsafe {
        write(2, raw_ptr(PREFIX), 5);
        write(2, name, cstr_len(name));
        write(2, raw_ptr(SUFFIX), 13);
        write(2, raw_ptr(NL), 1);
    }
}

// ---- entry point -------------------------------------------------------------
// The chunk is created once, lent to every copy with ^, and freed on the single exit path.
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const c: own(Chunk) = make_chunk();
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
                if fd < 0 {
                    report(name);
                    status = 1;
                } else {
                    if !copy_fd(fd, ^c) {
                        status = 1;
                    }
                    close_file(fd);
                }
            }
            i = i + 1;
        }
    }

    free_chunk(c);
    return status;
}
