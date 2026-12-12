bool checkInclusion(std::string_view s1, std::string_view s2) {
    if(s1.size() > s2.size()) return false;

    const int n1 = static_cast<int>(s1.size());
    
    std::array<int, 26> s1Count{};
    for(int i = 0; i < n1; i++) {
        s1Count[s1[i] - 'a']++;
        s1Count[s2[i] - 'a']--;
    }

    uint32_t matches = 0;
    // For matches in s1Count
    for(int i = 0; i < 26; i++) {
        if(s1Count[i] == 0) matches |= (1u << i);
    }

    if(matches == 0x3FFFFFF) return true;

    const int n2 = static_cast<int>(s2.size());
    int right = n1;
    int left = 0;
    while(right < n2) {
        // Ingest right character
        const int rightCharIdx = s2[right] - 'a';
        right++;

        // Spit out left character
        const int leftCharIdx = s2[left] - 'a';
        left++;

        if(--s1Count[rightCharIdx] == 0) {
            matches |= (1u << rightCharIdx);
        } else {
            matches = matches & (~(1 << rightCharIdx));
        }

        if(++s1Count[leftCharIdx] == 0) {
            matches |= (1u << leftCharIdx);
        } else {
            matches = matches & (~(1 << leftCharIdx));
        }

        if(matches == 0x3FFFFFF) return true;
    }
    return false;
}