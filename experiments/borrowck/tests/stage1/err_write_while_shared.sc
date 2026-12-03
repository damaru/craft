// expect: E001
own b = create;
borrow r = b;
write b;
read r;
