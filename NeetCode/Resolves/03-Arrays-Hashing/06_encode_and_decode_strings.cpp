std::string encode(const std::vector<std::string>& strs) {
    std::size_t maxSize = 0;
    for(const auto& str : strs) {
        maxSize += (str.size() + 1 + 3); // 1 for # and 3 for max length 200 of str
    }

    std::string resultString;
    resultString.reserve(maxSize);
    for(const auto& str : strs) {
        resultString.append(std::to_string(str.size()));
        resultString.push_back('#');
        resultString.append(str);
    }

    return resultString;
}

// Decodes a single string to a list of strings.
std::vector<std::string> decode(std::string_view s) {
    std::vector<std::string> resultVector;
    const char* current = s.data();
    const char* end = s.data() + s.size();

    while(current < end) {
        std::size_t length = 0;
        auto [ptr, _] = std::from_chars(current, end, length);
        current = ptr + 1; // Skip '#' after numbers
        resultVector.emplace_back(current, length);
        current += length;
    }

    return resultVector;
}