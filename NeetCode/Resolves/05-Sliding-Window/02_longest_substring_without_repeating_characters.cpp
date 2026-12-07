int lengthOfLongestSubstring(std::string_view s) {
    const int n = static_cast<int>(s.size());
    int left = 0;
    int right = left;
    int maxCount = 0;
    std::array<int, 256> stringIdxArray{};

    while(right < n) {
        const int currentCharIdx = s[right];
        if(stringIdxArray[currentCharIdx] != 0) {
            // Already seen character
            // Move left to next anchor
            left = std::max(left, stringIdxArray[currentCharIdx]);
        }

        maxCount = std::max(maxCount, (right - left + 1));
        stringIdxArray[currentCharIdx] = right + 1;
        right++;
    }
    return maxCount;
}