// expect: E300 line 8
// q: Q154
// The bound function must take the operation's parameters; a longer signature
// is E300.
requirement Talk(T: type) { fn speak(x: ref(T)) -> i32; }
struct Dog { age: i32 }
fn dog_speak(x: ref(Dog), y: i32) -> i32 { return x.age; }
satisfy Talk(Dog) { const speak = dog_speak; }
