bool isAnagram(std::string_view s, std::string_view t) {
    if(s.size() != t.size()) return false;

    std::array<uint16_t, 26> sCount{};
    for(const char c : s) {
        sCount[c - 'a']++;
    }

    for(const char c : t) {
        size_t charIdx = c - 'a';
        if(sCount[charIdx] == 0) return false;
        sCount[charIdx]--;
    }

    return true;
}