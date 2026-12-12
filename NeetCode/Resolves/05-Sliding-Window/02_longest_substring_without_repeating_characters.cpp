int lengthOfLongestSubstring(std::string_view s) {
    const int n = static_cast<int>(s.size());
    int left = 0;
    int right = left;
    std::array<int, 256> idxMap{};
    int maxCount = 0;

    while(right < n) {
        if(idxMap[s[right]] != 0) {
            // Already seen this character
            // KEEP left forward and not go back
            left = std::max(left, idxMap[s[right]]);
        }
        maxCount = std::max(maxCount, (right - left + 1));
        idxMap[s[right]] = right + 1;
        right++;
    }
    return maxCount;
}