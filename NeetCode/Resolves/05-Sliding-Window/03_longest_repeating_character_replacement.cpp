int characterReplacement(std::string_view s, int k) {
    const int n = static_cast<int>(s.size());
    int left = 0;
    int right = left;
    std::array<int, 26> windowLetterCount{};
    int bestCountEver = 0;
    int maxCount = 0;

    while(right < n) {
        const int rightIdx = static_cast<unsigned char>(s[right]) - 'A';
        windowLetterCount[rightIdx]++;
        bestCountEver = std::max(bestCountEver, windowLetterCount[rightIdx]);
        const int replacementsNeeded = (right - left + 1) - bestCountEver;

        if(replacementsNeeded > k) {
            const int leftIdx = static_cast<unsigned char>(s[left]) - 'A';
            windowLetterCount[leftIdx]--;
            left++;
        }

        const int width = (right - left + 1);
        maxCount = std::max(maxCount, width);
        right++;
    }

    return maxCount;
}