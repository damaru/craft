// C stdio standard streams: Stdin.read reads through C stdin, Stdout.write
// and flush go through C stdout, and the stream handles are zero-sized markers.
use io = include(std/io.sc);

fn main() -> i32 {
    var buf: [16]u8;
    var in_s: io.Stdin = io.stdin();
    match in_s.read(^buf[0..16]) {
        Result.Ok(n) => { if n != 5 { return 1; } }
        Result.Err(_) => { return 2; }
    }
    var data: [4]u8 = [79, 75, 33, 10];
    var out_s: io.Stdout = io.stdout();
    match out_s.write(data[..]) {
        Result.Ok(n) => { if n != 4 { return 3; } }
        Result.Err(_) => { return 4; }
    }
    match io.flush_stdout() {
        Result.Ok(_) => { }
        Result.Err(_) => { return 5; }
    }
    io.eprintln("err");
    return 0;
}
