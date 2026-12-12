// Encodes a list of strings to a single string.
std::string encode(const std::vector<std::string>& strs) {
    std::size_t count = 0;
    for(const auto& str : strs) {
        count += (str.size() + 1 + 3); // 1 for hash and 3 for max string len 200
    }

    std::string resultString;
    resultString.reserve(count);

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
        std::size_t length = 0;
        auto [nonNumberPos, _] = std::from_chars(current, end, length);
        current = (nonNumberPos + 1);
        resultVector.emplace_back(current, length);
        current += length;
    }
    return resultVector;
}