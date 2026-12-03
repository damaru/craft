// cat.sc: a pointer-heavy implementation of Unix `cat` in SafeC.
//
// Illustration of the language as specified in safec-spec.md. Not compiled.
// Constructs whose syntax is still open are marked TBD.


const BUF_SIZE: u64 = 4096;

// A chunk owns its bytes inline; the array length is part of its type.
struct Chunk {
    data: [BUF_SIZE]u8,
}

// ---- foreign functions: every call is unsafe ------------------------------
unsafe fn read(fd: i32, buf: ptr u8, n: u64) -> i64;
unsafe fn write(fd: i32, buf: ptr u8, n: u64) -> i64;
unsafe fn open(path: ptr u8, flags: i32, ...) -> i32;
unsafe fn close(fd: i32) -> i32;

// ---- heap chunk: one owner, moved and freed exactly once -------------------
fn make_chunk() -> own(Chunk) {
    const c: own(Chunk) = alloc_own(Chunk);
    return c;
}

fn free_chunk(c: own(Chunk)) -> void {
    free(c);
}

// ---- a view of the first n bytes; the slice cannot outlive the chunk -------
fn filled(a: lifetime, chunk: ref(a, Chunk), n: u64) -> slice(a, u8) {
    return chunk.data[0..n];
}

// ---- write a whole slice to fd, looping over short writes ------------------
fn write_all(fd: i32, data: []u8) -> i64 {
    const total: u64 = data.len;
    var done: u64 = 0;
    while done < total {
        var got: i64 = 0;
        unsafe {
            got = write(fd, raw_ptr(data) + done, total - done);
        }
        match got {
            -1 => { return -1; }
            0  => { return done as i64; }
            default => { done = done + (got as u64); }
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
            n = read(fd, raw_ptr(chunk.data), BUF_SIZE);
        }
        match n {
            0  => { running = false; }
            -1 => { ok = false; running = false; }
            default => {
                const view: []u8 = filled(&chunk, n as u64);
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
    unsafe { return open(path, 0); }
}

fn close_file(fd: i32) -> void {
    unsafe { close(fd); }
}

// Error text written to fd 2 by report(): "cat: " and a newline.
const PREFIX: [5]u8 = [5]u8{99, 97, 116, 58, 32};
const NL: [1]u8 = [1]u8{10};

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

// Writes "cat: NAME\n" to fd 2. The reason is not included: reading errno needs a
// C API that the language does not yet expose (see safec-spec.md section 13.3).
fn report(name: ptr u8) -> void {
    unsafe {
        write(2, raw_ptr(PREFIX), 5);
        write(2, name, cstr_len(name));
        write(2, raw_ptr(NL), 1);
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
