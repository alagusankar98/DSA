TreeNode* buildTreeHelper(const std::unordered_map<int, int>& inorderMap, const std::vector<int>& preorder, int& currentIdx, int left, int right) {
    if(left > right) return nullptr; // (left == right) still has a valid idx

    const int currentVal = preorder[currentIdx]; currentIdx++;
    const int inorderIdx = inorderMap.at(currentVal);
    TreeNode* newNode = new TreeNode(currentVal);
    newNode->left = buildTreeHelper(inorderMap, preorder, currentIdx, left, inorderIdx - 1);
    newNode->right = buildTreeHelper(inorderMap, preorder, currentIdx, inorderIdx + 1, right);

    return newNode;
}

TreeNode* buildTree(const std::vector<int>& preorder, const std::vector<int>& inorder) {
    std::unordered_map<int, int> inorderMap;
    const int n = static_cast<int>(inorder.size());
    inorderMap.reserve(n);
    for(int i = 0; i < n; i++) {
        inorderMap[inorder[i]] = i;
    }

    int currentIdx = 0;
    return buildTreeHelper(inorderMap, preorder, currentIdx, 0, n - 1);
}