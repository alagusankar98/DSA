std::string minWindow(std::string_view s, std::string_view t) {
    const int n1 = static_cast<int>(t.size());
    const int n2 = static_cast<int>(s.size());
    if(n1 > n2 || n1 == 0) return "";

    std::array<int, 256> diffCount{};
    for(int i = 0; i < n1; i++) {
        int charIdx = static_cast<unsigned char>(t[i]);
        diffCount[charIdx]++;
    }

    int totalMatchesNeeded = n1;
    int left = 0;
    int minIdx = -1;
    int minLength = std::numeric_limits<int>::max();
    for(int right = 0; right < n2; right++) {
        const int rightIdx = static_cast<unsigned char>(s[right]);
        if(diffCount[rightIdx]-- > 0) totalMatchesNeeded--;

        while(totalMatchesNeeded == 0) {
            // Truncate left to minimum
            const int windowLength = (right - left + 1);
            if(windowLength < minLength) {
                minIdx = left;
                minLength = windowLength;
            }

            const int leftIdx = static_cast<unsigned char>(s[left]);
            if(++diffCount[leftIdx] > 0) {
                // Spit out an essential character
                totalMatchesNeeded++;
            }
            left++;
        }
    }

    return (minIdx == -1) ? "" : std::string(s.data() + minIdx, minLength);
}