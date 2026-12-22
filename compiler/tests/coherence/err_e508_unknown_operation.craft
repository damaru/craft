// expect: E508 line 7
// q: Q140
// A `const` line naming an operation the requirement does not declare is E508.
requirement Talk(T: type) { fn speak(x: ref(T)) -> i32; }
struct Dog { age: i32 }
fn dog_speak(x: ref(Dog)) -> i32 { return x.age; }
satisfy Talk(Dog) { const speak = dog_speak; const bark = dog_speak; }
