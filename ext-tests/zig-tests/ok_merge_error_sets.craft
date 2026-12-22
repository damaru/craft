// source: refs/zig/test/behavior/merge_error_sets.zig
// tags: portable zig needs-libc
// c-note: merged error set A||B modelled as i32 codes (1=FileNotFound,2=NotDir,3=OutOfMemory); foo returns NotDir, panic on other arms becomes return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn foo() -> i32 {
    return 2;
}

fn main() -> i32 {
    var err: i32 = foo();
    if (err == 0) {
        exit(1);
    }
    match (err) {
        3 => {
            exit(1);
        }
        1 => {
            exit(1);
        }
        2 => {
        }
        default => {
            exit(1);
        }
    }
    return 0;
}
