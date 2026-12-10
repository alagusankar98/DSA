int getSum(int a, int b) {
    while(b != 0) { // Use b as carry
        int carry = a & b;
        a = a ^ b;
        b = carry << 1;
    }
    return a;
}