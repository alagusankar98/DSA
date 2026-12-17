int lengthOfLongestSubstring(std::string_view s) {
    const int n = static_cast<int>(s.size());
    int left = 0;
    int right = left;
    std::array<int, 256> letterCount{};
    int maxCount = 0;

    while(right < n) {
        const int rightIdx = static_cast<unsigned char>(s[right]);
        if(letterCount[rightIdx]) {
            left = std::max(left, letterCount[rightIdx]);
        }
        const int width = (right - left + 1);
        maxCount = std::max(maxCount, width);
        letterCount[rightIdx] = right + 1;
        right++;
    }
    return maxCount;
}