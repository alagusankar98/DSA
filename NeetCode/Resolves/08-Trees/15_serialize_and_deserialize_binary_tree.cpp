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
    // 1,2,#,#,3,4,#,#,5,#,#,
    std::string resultString;
    serializeHelper(root, resultString);
    return resultString;
}

TreeNode* deserializeHelper(const char*& begin, const char* end) {
    if(begin >= end) return nullptr;

    if(*begin == '#') {
        begin += 2;  // Skip '#' and ','
        return nullptr;
    }

    int number = 0;
    auto [nonNumberPos, ec] = std::from_chars(begin, end, number);
    if(nonNumberPos == begin || ec != std::errc{}) return nullptr;

    TreeNode* newNode = new TreeNode(number);
    begin = nonNumberPos + 1; // To skip ','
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