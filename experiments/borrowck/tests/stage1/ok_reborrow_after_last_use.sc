own b = create;
borrow r = b;
read r;
borrow mut m = b;
write m;
free b;
