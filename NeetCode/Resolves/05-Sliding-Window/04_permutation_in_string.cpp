bool checkInclusion(std::string_view s1, std::string_view s2) {
    const int n1 = static_cast<int>(s1.size());
    const int n2 = static_cast<int>(s2.size());
    if(n1 > n2) return false;
    std::array<uint16_t, 26> diffCount{};

    for(int i = 0; i < n1; i++) {
        diffCount[static_cast<unsigned char>(s1[i]) - 'a']++;
        diffCount[static_cast<unsigned char>(s2[i]) - 'a']--;
    }

    uint32_t matches = 0;
    static constexpr uint32_t ALL_ONES = (1u << 26) - 1;
    for(int i = 0; i < 26; i++) {
        if(diffCount[i] == 0) matches |= (1u << i);
    }

    for(int right = n1, left = 0; right < n2; right++, left++) {
        if(matches == ALL_ONES) return true;

        const int rightIdx = static_cast<unsigned char>(s2[right]) - 'a';
        const int leftIdx = static_cast<unsigned char>(s2[left]) - 'a';
        if(rightIdx == leftIdx) continue; // Same character on left & right nullify below statements

        const int leftMask = (1u << leftIdx);
        const int rightMask = (1u << rightIdx);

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