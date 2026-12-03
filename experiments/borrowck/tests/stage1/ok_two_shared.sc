own b = create;
borrow r1 = b;
borrow r2 = b;
read r1;
read r2;
free b;
