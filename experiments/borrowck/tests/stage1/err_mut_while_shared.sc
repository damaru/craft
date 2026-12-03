// expect: E001
own b = create;
borrow r = b;
borrow mut m = b;
write m;
read r;
