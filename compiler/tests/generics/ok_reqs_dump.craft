// dump: reqs
// q: Q140
// Dump coverage for the requirement/satisfaction tables: one source
// requirement with an operation, its satisfaction and bound function, plus
// the parameter names in requirement predicates (B18/ISS-672).
requirement Talk(T: type) {
    fn speak(self: ref(T)) -> i32;
}

struct Dog { age: i32 }

fn dog_speak(self: ref(Dog)) -> i32 {
    return self.age;
}

satisfy Talk(Dog) { const speak = dog_speak; }

fn main() -> i32 {
    return 0;
}
