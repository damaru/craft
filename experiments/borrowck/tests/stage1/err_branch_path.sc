// expect: E001
own b = create;
borrow r = b;
if * {
  write b;
} else {
  read r;
}
read r;
