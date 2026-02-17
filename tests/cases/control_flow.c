int main() {
  int i = 0;
  int sum = 0;
  while (i <= 10) {
    sum = sum + i;
    i = i + 1;
  }
  if (sum == 55) {
    return 55;
  }
  return 0;
}
