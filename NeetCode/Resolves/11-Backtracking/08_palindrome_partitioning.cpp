bool isPalindrome(std::string_view s) {
    const int n = static_cast<int>(s.size());
    int left = 0;
    int right = n - 1;
    while(left < right) {
        if(s[left] != s[right]) return false;
        left++;
        right--;
    }
    
    return true;
}

struct PalindromeContext {
    std::string_view s;
    std::vector<std::vector<std::string>>& resultVector;
    std::vector<std::string>& path;
};

void palindromeHelper(PalindromeContext& obj, std::size_t i) {
    if(i >= obj.s.size()) {
        obj.resultVector.push_back(obj.path);
        return;
    }

    for(std::size_t j = i; j < obj.s.size(); j++) {
        auto currentStringView = std::string_view(obj.s.data() + i, (j - i + 1));
        if(isPalindrome(currentStringView)) {
            obj.path.emplace_back(currentStringView);
            palindromeHelper(obj, j + 1);
            obj.path.pop_back();
        }
    }
}

std::vector<std::vector<std::string>> partition(std::string_view s) {
    std::vector<std::vector<std::string>> resultVector;
    std::vector<std::string> path;
    path.reserve(s.size());

    PalindromeContext obj{s, resultVector, path};
    palindromeHelper(obj, 0);
    return resultVector;
}