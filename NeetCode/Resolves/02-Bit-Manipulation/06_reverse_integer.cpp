int reverse(int x) {
    static constexpr int INT_MAX_TRIM = std::numeric_limits<int>::max() / 10;
    static constexpr int INT_MIN_TRIM = std::numeric_limits<int>::min() / 10;
    int reverseNum = 0;

    while(x != 0) {
        int digit = x % 10;
        if(reverseNum > INT_MAX_TRIM || (reverseNum == INT_MAX_TRIM && digit > 7)) return 0;
        if(reverseNum < INT_MIN_TRIM || (reverseNum == INT_MIN_TRIM && digit < -8)) return 0;

        reverseNum = (reverseNum * 10) + digit;
        x = x / 10;
    }

    return reverseNum;
}