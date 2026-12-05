use io = include("std/io.sc");

fn process_lines(n: usize) -> i32 {
    for i in 0..n {
        defer { io.println_i64(i as i64); }
        if i == 2 {
            break;
        }
    }
    return 0;
}

fn main() -> i32 {
    return process_lines(5);
}