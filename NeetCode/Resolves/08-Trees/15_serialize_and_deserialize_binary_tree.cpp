void serializeHelper(const TreeNode* root, std::string& resultString) {
    if(!root) {
        resultString.append("#,");
        return;
    }
    resultString.append(std::to_string(root->val));
    resultString.push_back(',');
    serializeHelper(root->left, resultString);
    serializeHelper(root->right, resultString);
}
// Encodes a tree to a single string.
std::string serialize(const TreeNode* root) {
    std::string resultString;
    serializeHelper(root, resultString);
    return resultString;
}

TreeNode* deserializeHelper(const char*& begin, const char* end) {
    if(begin >= end) return nullptr;

    if(*begin == '#') {
        begin += 2;
        return nullptr;
    }

    int number = 0;
    auto [ptr, ec] = std::from_chars(begin, end, number);
    if(ec != std::errc{}) {
        begin = end;
        return nullptr;
    }
    TreeNode* newNode = new TreeNode(number);
    begin = ptr + 1;
    newNode->left = deserializeHelper(begin, end);
    newNode->right = deserializeHelper(begin, end);
    return newNode;
}

// Decodes your encoded data to tree.
TreeNode* deserialize(std::string_view data) {
    const char* begin = data.data();
    const char* end = begin + data.size();
    return deserializeHelper(begin, end);
}