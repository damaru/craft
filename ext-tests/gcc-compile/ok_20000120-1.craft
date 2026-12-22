// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000120-1.c
// tags: portable c89
// c-note: the extern letters[27] declaration is dropped in favor of the
// c-note: definition, spelled as a str const; the assignment inside the
// c-note: subscript is sequenced explicitly through nxt.
const letters: str = "AbCdefghiJklmNopQrStuVwXyZ";
var letter: c_char = 0;
var letter_number: i32 = 0;
fn pad_home1() -> void {
    unsafe {
        var nxt: u8 = letters[(letter_number + 1) as usize];
        if (nxt != 0) {
            letter_number = letter_number + 1;
        } else {
            letter_number = 0;
        }
        letter = letters[letter_number as usize] as c_char;
    }
}
