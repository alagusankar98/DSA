std::string minWindow(std::string_view s, std::string_view t) {
    const int n1 = static_cast<int>(s.size());
    const int n2 = static_cast<int>(t.size());

    if(n1 < n2 || n2 == 0) return "";

    std::array<int, 256> diffCount{};
    for(const char c : t) {
        diffCount[static_cast<unsigned char>(c)]++;
    }

    int matches = 0;
    for(int i = 0; i < 256; i++) {
        if(diffCount[i] == 0) matches++;
    }

    int left = 0;
    int right = left;
    int minLeftIdx = -1;
    int minLength = std::numeric_limits<int>::max();

    while(right < n1) {
        const int rightIdx = static_cast<unsigned char>(s[right]);
        if(--diffCount[rightIdx] == 0) matches++;

        if(matches == 256) {
            while(left <= right) {
                const int leftIdx = static_cast<unsigned char>(s[left]);

                if((right - left + 1) < minLength) {
                    minLength = (right - left + 1);
                    minLeftIdx = left;
                }

                if(diffCount[leftIdx]++ == 0) {
                    matches--;
                    left++;
                    break;
                }
                left++;
            }
        }
        right++;
    }

    return minLeftIdx == -1 ? "" : std::string(s.data() + minLeftIdx, minLength);
}