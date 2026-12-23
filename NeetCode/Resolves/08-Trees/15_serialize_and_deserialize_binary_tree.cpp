void serializeHelper(TreeNode* root, std::string& resultString) {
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
std::string serialize(TreeNode* root) {
    std::string resultString;
    serializeHelper(root, resultString);
    return resultString;
}

TreeNode* deserializeHelper(const char*& begin, const char* end) {
    if(begin >= end) return nullptr; // End of tree

    if(*begin == '#') {
        // Nullptr termination character
        begin += 2; // Skip "#,"
        return nullptr;
    }

    int number = 0;
    auto [nonNumberPos, ec] = std::from_chars(begin, end, number);
    if(ec != std::errc{}) {
        // Return early on some other error
        begin = end;
        return nullptr;
    }
    begin = nonNumberPos + 1; // To skip ','
    TreeNode* newNode = new TreeNode(number);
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