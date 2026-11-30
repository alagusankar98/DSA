int reverse(int x) {
    int result = 0;
    static constexpr int INT_MAX_TRIM = std::numeric_limits<int>::max() / 10;
    static constexpr int INT_MIN_TRIM = std::numeric_limits<int>::min() / 10;
    while(x != 0) {
        int digit = x % 10;
        if( (result > INT_MAX_TRIM) || (result < INT_MIN_TRIM) || ((result == INT_MAX_TRIM) && (digit > 7)) || ((result == INT_MIN_TRIM) && (digit < -8)) ) {
            // Positive and negative overflow
            return 0;
        }
        result = (result * 10) + digit;
        x = x / 10;
    }
    return result;
}