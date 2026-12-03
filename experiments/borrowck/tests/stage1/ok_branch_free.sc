own b = create;
borrow r = b;
read r;
if * {
  free b;
} else {
  read b;
}
