 int characterReplacement(std::string_view s, int k) {
    const int n = static_cast<int>(s.size());
    int left = 0;
    int right = left;
    int maxCount = 0;
    int bestEverCount = 0;
    std::array<int, 26> windowLetterCount{};

    while(right < n) {
        const int rightIdx = static_cast<unsigned char>(s[right]) - 'A';
        windowLetterCount[rightIdx]++;

        bestEverCount = std::max(bestEverCount, windowLetterCount[rightIdx]);
        const int nonUniqueNums = (right - left + 1) - bestEverCount;

        if(nonUniqueNums > k) {
            const int leftIdx = static_cast<unsigned char>(s[left]) - 'A';
            windowLetterCount[leftIdx]--;
            left++;
        }
        maxCount = std::max(maxCount, (right - left + 1));
        right++;
    }
    return maxCount;
}