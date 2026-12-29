bool checkInclusion(std::string_view s1, std::string_view s2) {
    const int n1 = static_cast<int>(s1.size());
    const int n2 = static_cast<int>(s2.size());
    if(n1 > n2) return false;
    std::array<int, 26> diffCount{};

    for(int i = 0; i < n1; i++) {
        diffCount[static_cast<unsigned char>(s1[i]) - 'a']++;
        diffCount[static_cast<unsigned char>(s2[i]) - 'a']--;
    }

    uint32_t matches = 0;
    for(int i = 0; i < 26; i++) {
        if(diffCount[i] == 0) matches |= (1u << i);
    }

    static constexpr uint32_t ALL_ONES = (1u << 26) - 1; // Represents 26 ones
    for(int left = 0, right = n1; right < n2; left++, right++) {
        if(matches == ALL_ONES) return true;

        const int leftIdx = static_cast<unsigned char>(s2[left]) - 'a';
        const int rightIdx = static_cast<unsigned char>(s2[right]) - 'a';
        if(leftIdx == rightIdx) continue; // Both nullify each other

        const uint32_t leftMask = (1u << leftIdx);
        const uint32_t rightMask = (1u << rightIdx);

        if(++diffCount[leftIdx] == 0) {
            matches |= leftMask;
        } else {
            matches &= (~leftMask);
        }

        if(--diffCount[rightIdx] == 0) {
            matches |= rightMask;
        } else {
            matches &= (~rightMask);
        }
    }

    return (matches == ALL_ONES);
}