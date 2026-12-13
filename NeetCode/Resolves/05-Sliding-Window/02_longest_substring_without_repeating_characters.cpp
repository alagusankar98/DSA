int lengthOfLongestSubstring(std::string_view s) {
    const int n = static_cast<int>(s.size());
    int left = 0;
    int right = left;
    int maxCount = 0;
    std::array<int, 256> charIdxMap{};

    while(right < n) {
        int rightIdx = static_cast<unsigned char>(s[right]);
        if(charIdxMap[rightIdx] != 0) {
            // Already seen this character
            left = std::max(left, charIdxMap[rightIdx]);
        }
        maxCount = std::max(maxCount, (right - left + 1));
        charIdxMap[rightIdx] = right + 1;
        right++;
    }
    return maxCount;
}