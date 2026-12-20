// cat.sc: Unix `cat` in 100% safe SafeC.
//
// The original spec/examples/cat.sc was a pointer-heavy illustration: hand-declared
// FFI (`unsafe fn read/write/close/open`), raw pointer chunks, manual `box`/`free`.
// This rewrite keeps the same behavior — copy each named file (or stdin) to stdout —
// but every C interaction goes through the safe stdlib wrappers:
//
//   std/os  — command line arguments as owned `str` (no argv pointers)
//   std/fs  — File.open with Drop-based closing (no manual free)
//   std/rw  — copy_all pumps Reader→Writer, handling short reads/writes and EINTR
//   std/io  — stdout/stderr streams
//
// This unit contains no `unsafe`, no `cinclude`, no raw pointers and no fixed
// addresses: it is safe SafeC end to end (spec §3.1 "Core SafeC").
//
// Build: safec build examples/cat/cat.sc -o cat   (links libsafec)

use fs = include(std/fs.sc);
use io = include(std/io.sc);
use os = include(std/os.sc);
use rw = include(std/rw.sc);
use text = include(std/str.sc);

// "cat: <name>: <reason>\n" to stderr, built from safe strings.
fn report(name: str, reason: str) -> void {
    var msg: text.String = text.String.from_str("cat: ");
    msg.push_str(name);
    msg.push_str(": ");
    msg.push_str(reason);
    io.eprintln(msg.as_str());
}

// Copy one open file to stdout. The file closes itself via Drop(File) (std/fs).
fn copy_file(path: str) -> bool {
    match fs.File.open(path) {
        Err(_) => {
            report(path, "cannot open");
            return false;
        }
        Ok(f) => {
            var file: fs.File = f;
            var out: io.Stdout = io.stdout();
            match rw.copy_all(fs.File, io.Stdout, ^file, ^out) {
                Err(_) => {
                    // copy_all can fail reading the source or writing stdout
                    // (EPIPE, disk full); do not claim it was a read error.
                    report(path, "i/o error");
                    return false;
                }
                Ok(_) => { return true; }
            }
        }
    }
}

// Copy stdin to stdout.
fn copy_stdin() -> bool {
    var inp: io.Stdin = io.stdin();
    var out: io.Stdout = io.stdout();
    match rw.copy_all(io.Stdin, io.Stdout, ^inp, ^out) {
        Err(_) => {
            report("-", "i/o error");
            return false;
        }
        Ok(_) => { return true; }
    }
}

// ---- cat: the entry point ---------------------------------------------------
// With no arguments cat copies standard input; otherwise each argument names a
// file, and "-" also names standard input.
fn main() -> i32 {
    const args = os.args();
    var status: i32 = 0;

    if args.len() <= 1 {
        if !copy_stdin() {
            status = 1;
        }
    } else {
        var i: usize = 1; // args.get(0) is the program name
        while i < args.len() {
            match args.get(i) {
                None => { }
                Some(name) => {
                    if name == "-" {
                        if !copy_stdin() {
                            status = 1;
                        }
                    } else {
                        if !copy_file(name) {
                            status = 1;
                        }
                    }
                }
            }
            i = i + 1;
        }
    }

    return status;
}