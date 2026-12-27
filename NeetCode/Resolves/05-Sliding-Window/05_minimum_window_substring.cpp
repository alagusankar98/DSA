std::string minWindow(std::string_view s, std::string_view t) {
    const int n1 = static_cast<int>(t.size());
    const int n2 = static_cast<int>(s.size());
    if(n1 > n2) return "";
    std::array<int, 256> diffCount{};
    for(const unsigned char c : t) {
        diffCount[c]++;
    }

    int totalMatchesNeeded = n1;
    int minIdx = -1;
    int minLength = std::numeric_limits<int>::max();
    for(int left = 0, right = 0; right < n2; right++) {
        const int rightIdx = static_cast<unsigned char>(s[right]);
        if(diffCount[rightIdx]-- > 0) totalMatchesNeeded--;

        while(totalMatchesNeeded == 0) {
            const int currentWidth = (right - left + 1);
            if(currentWidth < minLength) {
                minLength = currentWidth;
                minIdx = left;
            }

            const int leftIdx = static_cast<unsigned char>(s[left]);
            if(++diffCount[leftIdx] > 0) {
                totalMatchesNeeded++;
            }
            left++;
        }
    }

    return (minIdx == -1) ? "" : std::string(s.data() + minIdx, minLength);
}