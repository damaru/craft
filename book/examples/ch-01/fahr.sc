use io = include("std/io.sc");

const LOWER: i32 = 0;
const UPPER: i32 = 300;
const STEP: i32 = 20;

fn main() -> i32 {
    var fahr: i32 = LOWER;
    while fahr <= UPPER {
        const cels = 5 * (fahr - 32) / 9;
        io.println_pair(fahr, cels);
        fahr += STEP;
    }
    return 0;
}