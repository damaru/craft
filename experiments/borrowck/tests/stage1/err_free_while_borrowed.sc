// expect: E001
own b = create;
borrow r = b;
free b;
read r;
