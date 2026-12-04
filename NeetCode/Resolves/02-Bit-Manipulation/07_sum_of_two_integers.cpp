int getSum(int a, int b) {
    while(b != 0) { // b is carry
        int carry = a & b;
        a = a ^ b; // a is sum
        b = (carry << 1); // Left shift carry before next iteration
    }
    return a;
}