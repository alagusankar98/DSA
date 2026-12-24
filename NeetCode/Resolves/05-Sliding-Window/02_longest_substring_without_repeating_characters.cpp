int lengthOfLongestSubstring(std::string_view s) {
    const int n = static_cast<int>(s.size());
    int left = 0;
    int right = left;
    int maxCount = 0;
    std::array<int, 256> idxMap{};

    while(right < n) {
        const int rightIdx = static_cast<unsigned char>(s[right]);
        if(idxMap[rightIdx] > 0) {
            left = std::max(left, idxMap[rightIdx]);
        }
        idxMap[rightIdx] = right + 1;
        const int width = (right - left + 1);
        maxCount = std::max(maxCount, width);
        right++;
    }
    return maxCount;
}