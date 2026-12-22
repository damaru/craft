// exit: 0
// q: Q119
// ISS-714: char-element casts inside a file-scope const aggregate must lower
// as C99 constant expressions rather than inline helper calls.
const S: [3]c_char = ['x' as c_char, 'y' as c_char, 0 as c_char];

fn main() -> i32 {
    return S[2] as i32;
}
