// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/991214-2.c
// tags: portable c89 needs-cpp
// c-note: STACK_SIZE is undefined, so HISTO_SIZE folds to 36. The
// c-note: extern ints become defined var globals read through temps
// c-note: inside unsafe each iteration.
var nrows: i32 = 0;
var or_num_angles: i32 = 0;
struct Histo { value: f64, count: i32 }
var add_histo: [10][2][36][36]Histo = [[[[Histo { value: 0.0, count: 0 }, ..], ..], ..], ..];
fn cmd_connection_statistics() -> void {
    var i: i32 = 0;
    while (true) {
        var nr: i32 = 0;
        unsafe {
            nr = nrows;
        }
        if (!(i < nr)) {
            break;
        }
        for (var j: i32 = 0; j < 2; j += 1) {
            var k: i32 = 0;
            while (true) {
                var na: i32 = 0;
                unsafe {
                    na = or_num_angles;
                }
                if (!(k < na)) {
                    break;
                }
                k += 1;
            }
        }
        i += 1;
    }
}
