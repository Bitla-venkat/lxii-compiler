int main() {
    int a;
    int b;
    a = 15;
    b = 27;
    printf("a = %d, b = %d\n", a, b);
    printf("Enter a number: ");
    scanf("%d", &a);
    for(int i = 0; i < a; i++) {
        printf("%d ", i);
    }
    printf("\nYou entered: %d\n", a);
    return a;
}
