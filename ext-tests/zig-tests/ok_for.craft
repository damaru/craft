// source: refs/zig/test/behavior/for.zig
// tags: portable zig
// c-note: for continue/break-outer/continue-outer checks kept with labelled loops; range-for over empty tuple and basic-for buffer fill reduced to index loops with same break/continue semantics
fn main() -> i32 {
    var array: [5]i32 = [1, 2, 3, 4, 5];
    var sum: i32 = 0;
    outer1: while (true) {
        var done: bool = true;
        for (var i: usize = 0; i < 5; i += 1) {
            var x: i32 = array[i];
            sum += x;
            if (x < 3) { continue; }
            done = false;
            break;
        }
        break outer1;
    }
    if (sum != 6) { return 1; }
    var count: usize = 0;
    outer: while (true) {
        for (var j: usize = 0; j < 4; j += 1) {
            count += 1;
            break outer;
        }
        break;
    }
    if (count != 1) { return 1; }
    var counter: usize = 0;
    outer2: for (var k: usize = 0; k < 4; k += 1) {
        for (var m: usize = 0; m < 4; m += 1) {
            counter += 1;
            continue outer2;
        }
    }
    if (counter != 4) { return 1; }
    return 0;
}
