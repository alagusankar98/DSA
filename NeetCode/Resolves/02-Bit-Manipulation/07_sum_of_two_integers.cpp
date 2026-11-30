int getSum(int a, int b) {
    int sum = 0;
    bool carry = false;
    while((a && b) || carry) {
        bool digitA = (a & 1);
        bool digitB = (b & 1);
        bool sumBit = ((!digitA) && ((!digitB && carry) || (digitB && !carry))) || (digitA && ((!digitB && !carry) || (digitB && carry)));
        carry = digitA ^ digitB ^ carry;
        sum = (sum << 1) + sumBit;
        a = a >> 1;
        b = b >> 1;
    }
    return sum;
}