std::string encode(const std::vector<string>& strs) {
    std::string resultString;
    for(const auto& str : strs) {
        resultString.append(std::to_string(str.size()));
        resultString.push_back('#');
        resultString.append(str);
    }
    return resultString;
}

// Decodes a single string to a list of strings.
std::vector<std::string> decode(std::string_view s) {
    const char* current = s.data();
    const char* end = s.data() + s.size();
    std::vector<std::string> resultVector;
    while(current < end) {
        int length = 0;
        auto [ptr, _] = std::from_chars(current, end, length);
        ptr++;
        resultVector.emplace_back(ptr, length);
        current = (ptr + length);
    }
    return resultVector;
}