// Runtime test for std/io P2 API: read_to_end, flushing, try_print,
// Printer formatting, BufWriter, and BufReader.lines over varying input.
use io = include(std/io.sc);
use rw = include(std/rw.sc);
use vec = include(std/vec.sc);

fn main() -> i32 {
    var bytes: [6]u8 = [97, 98, 99, 100, 101, 102];
    var out: vec.Vec(u8) = vec.Vec.new();
    var sr = rw.SliceReader.new(bytes[0..6]);
    match io.read_to_end(^sr, ^out) {
        Ok(n) => { if n != 6 || out.len() != 6 { return 1; } }
        Err(_) => { return 2; }
    }
    io.flush_stdout() or else (e) { const _ = e; return 3; };
    io.try_print("n=") or else (e) { const _ = e; return 4; };
    io.try_println("42") or else (e) { const _ = e; return 5; };

    var p = io.Printer.begin(false);
    var x: u32 = 7;
    var y: u32 = 8;
    p.arg(&x);
    p.arg(&y);
    p.end(true) or else (e) { const _ = e; return 6; };

    var label: str = "a";
    var z: u32 = 9;
    var p2 = io.Printer.begin(false);
    p2.arg(&label);
    p2.arg(&x);
    p2.arg(&z);
    p2.end(true) or else (e) { const _ = e; return 7; };

    var bw = io.BufWriter(io.Stdout).new(io.stdout());
    rw.write_str(^bw, "buf\n") or else (e) { const _ = e; return 8; };
    bw.flush() or else (e) { const _ = e; return 9; };

    // CRLF and LF line ends: two lines, CR stripped from the first.
    var data: [9]u8 = [111, 110, 101, 13, 10, 116, 119, 111, 10];
    var sr2 = rw.SliceReader.new(data[0..9]);
    var br = io.BufReader.new(sr2);
    var ls = br.lines();
    var count: u32 = 0;
    var done: bool = false;
    while !done {
        match ls.next() {
            None => { done = true; }
            Some(res) => {
                match res {
                    Ok(line) => {
                        count = count + 1;
                        if count == 1 && line.len() != 3 { return 10; }
                        if count == 2 && line.len() != 3 { return 11; }
                    }
                    Err(_) => { return 12; }
                }
            }
        }
    }
    if count != 2 { return 13; }
    return 0;
}
