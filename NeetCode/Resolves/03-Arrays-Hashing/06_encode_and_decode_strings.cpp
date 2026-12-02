// Encodes a list of std::strings to a single std::string.
std::string encode(vector<std::string>& strs) {
    std::string resultString;
    std::size_t count = 0;
    for(const auto& str : strs) {
        count += (str.size() + 1 + 3); // 1 for '#' and 3 for maximum length string '200'
    }

    resultString.reserve(count);

    for(const auto& str : strs) {
        resultString.append(std::to_string(str.size()));
        resultString.push_back('#');
        resultString.append(str);
    }

    return resultString;
}

// Decodes a single std::string to a list of std::strings.
std::vector<std::string> decode(std::string_view s) {
    std::vector<std::string> resultVector;
    const char* current = s.data();
    const char* end = s.data() + s.size();

    while(current < end){
        std::size_t length = 0;
        auto [ptr, _] = std::from_chars(current, end, length);
        current = ptr + 1; // To Skip over '#'
        resultVector.emplace_back(current, length);
        current += length;
    }

    return resultVector;
}