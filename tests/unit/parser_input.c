int twice(int x) {
  return x + x;
}

int main() {
  int v = 3;
  if (v < 10) {
    return twice(v);
  }
  return 0;
}
