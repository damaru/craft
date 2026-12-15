// expect: E508 line 9
// `requires by` is legal only when an operation of the requirement carries a
// `requires` clause; this requirement's operation has none.
requirement Talk(T: type) { fn speak(x: ref(T)) -> i32; }
struct Dog { age: i32 }
fn dog_speak(x: ref(Dog)) -> i32 { return x.age; }
satisfy Talk(Dog) {
    const speak = dog_speak;
    requires by assume("caller checked");
}
