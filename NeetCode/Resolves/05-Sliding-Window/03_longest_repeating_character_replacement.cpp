int characterReplacement(std::string_view s, int k) {
    const int n = static_cast<int>(s.size());
    int left = 0;
    int right = left;
    int maxCount = 0;
    std::array<uint16_t, 26> windowLetterCount{};

    while(right < n) {
        // Ingest 'right' idx character
        windowLetterCount[s[right] - 'A']++;

        uint16_t longestChar = 0;
        for(const uint16_t count : windowLetterCount) {
            longestChar = std::max(longestChar, count);
        }

        // windowLetterCount stores count for [left, right] window
        uint16_t nonUniqueChars = (right - left + 1) - longestChar;

        if(nonUniqueChars > k) {
            // windowLetterCount[left .... right] is invalid now

            // Move left anchor forward
            // Spit left anchor's character from count
            windowLetterCount[s[left] - 'A']--;
            left++;
            // Window is now valid again
        }

        maxCount = std::max(maxCount, (right - left + 1));
        right++;
    }

    return maxCount;
}