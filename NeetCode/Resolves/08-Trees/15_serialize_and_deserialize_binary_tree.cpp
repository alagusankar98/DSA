void serializeHelper(TreeNode* root, std::string& serializedString) {
    if(!root) {
        serializedString.append("#,");
        return;
    }

    serializedString.append(std::to_string(root->val));
    serializedString.push_back(',');
    serializeHelper(root->left, serializedString);
    serializeHelper(root->right, serializedString);
}

// Encodes a tree to a single string.
std::string serialize(TreeNode* root) {
    std::string serializedString;
    serializeHelper(root, serializedString);
    return serializedString;
}

TreeNode* deserializeHelper(const char*& idx, const char* end) {
    if(idx >= end) return nullptr;

    if(*idx == '#') {
        idx += 2;
        return nullptr;
    }

    int number = 0;
    auto [ptr, ec] = std::from_chars(idx, end, number);
    idx = ptr + 1; // To skip ','
    TreeNode* newNode = new TreeNode(number);
    newNode->left = deserializeHelper(idx, end);
    newNode->right = deserializeHelper(idx, end);
    return newNode;
}

// Decodes your encoded data to tree.
TreeNode* deserialize(std::string_view data) {
    const char* idx = data.data();
    const char* end = idx + data.size();
    return deserializeHelper(idx, end);
}