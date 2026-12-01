int getSum(int a, int b) {
    // Use b as carry and a as sum
    while(b != 0) {
        int carry = (a & b); // Individual carry bit
        a = (a ^ b); // Sum without carry
        b = carry << 1; // Similar to how shift works in base-10 addition
    }
    return a;
}