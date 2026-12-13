int characterReplacement(std::string_view s, int k) {
    const int n = static_cast<int>(s.size());
    int left = 0;
    int right = left;
    int maxCount = 0;
    int bestCountEver = 0;
    std::array<int, 26> windowLetterCount{};

    while(right < n) {
        const int rightIdx = static_cast<unsigned char>(s[right]) - 'A';
        // Ingest right character
        windowLetterCount[rightIdx]++;

        bestCountEver = std::max(bestCountEver, windowLetterCount[rightIdx]);

        const int nonUniqueChars = (right - left + 1) - bestCountEver;

        if(nonUniqueChars > k) {
            const int leftIdx = static_cast<unsigned char>(s[left]) - 'A';
            windowLetterCount[leftIdx]--;
            left++;
        }

        maxCount = std::max(maxCount, (right - left + 1));
        right++;
    }
    return maxCount;
}