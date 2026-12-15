use io = include(std/io.sc);

fn count_words(text: str) -> usize {
    var words: usize = 0;
    var in_word: bool = false;
    for b in text {
        const is_space = (b == ' ') || (b == '\n') || (b == '\t');
        if is_space {
            in_word = false;
        } else {
            if !in_word {
                words += 1;
                in_word = true;
            }
        }
    }
    return words;
}

fn main() -> i32 {
    const sample = "safe systems programming\twithout UB\n";
    const n = count_words(sample);
    io.println("words:", n);
    return 0;
}
