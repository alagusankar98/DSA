int lengthOfLongestSubstring(std::string_view s) {
    int maxCount = 0;
    const int n = static_cast<int>(s.size());
    int left = 0;
    int right = left;
    std::array<int, 256> alphabetFlags{};
    

    while(right < n) {
        // Use right to consume unique characters
        while((right < n) && alphabetFlags[s[right]] == 0) {
            alphabetFlags[s[right]]++;
            right++;
        }

        maxCount = std::max(maxCount, (right - left));
        while((left < right) && alphabetFlags[s[right]] != 0) {
            alphabetFlags[s[left]]--;
            left++;
        }
    }
    return maxCount;
}