int lengthOfLongestSubstring(std::string_view s) {
    const int n = static_cast<int>(s.size());
    int left = 0;
    int right = left;
    std::array<int, 256> idxMap{};
    int maxCount = 0;

    while(right < n) {
        const int rightIdx = static_cast<unsigned char>(s[right]);
        if(idxMap[rightIdx] > 0) {
            // Already seen character
            left = std::max(left, idxMap[rightIdx]);
        }
        const int width = (right - left + 1);
        maxCount = std::max(maxCount, width);
        idxMap[rightIdx] = right + 1;
        right++;
    }
    return maxCount;
}