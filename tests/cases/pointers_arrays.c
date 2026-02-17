int main() {
  int a[4];
  int *p = a;

  p[0] = 10;
  p[1] = 20;
  p[2] = 30;
  p[3] = 40;

  return *(p + 2) + *(a + 1);
}
