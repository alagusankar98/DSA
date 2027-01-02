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

struct PartitionContext {
    std::string_view s;
    std::vector<std::vector<std::string>>& resultVector;
    std::vector<std::string>& path;
};

void partitionHelper(PartitionContext& obj, std::size_t i) {
    if(i >= obj.s.size()) {
        obj.resultVector.push_back(obj.path);
        return;
    }

    for(std::size_t j = i; j < obj.s.size(); j++) {
        std::string_view currentStringView = std::string_view(obj.s.data() + i, (j - i + 1));
        if(isPalindrome(currentStringView)) {
            // Explore further
            obj.path.emplace_back(currentStringView);
            partitionHelper(obj, j + 1);
            obj.path.pop_back();
        }
    }
}

std::vector<std::vector<std::string>> partition(std::string_view s) {
    std::vector<std::vector<std::string>> resultVector;
    std::vector<std::string> path;
    path.reserve(s.size());

    PartitionContext obj{s, resultVector, path};
    partitionHelper(obj, 0);
    return resultVector;
}