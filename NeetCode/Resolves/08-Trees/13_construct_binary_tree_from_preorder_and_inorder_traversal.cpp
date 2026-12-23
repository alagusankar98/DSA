TreeNode* buildTreeHelper(const std::unordered_map<int, int>& inorderIdxMap, const std::vector<int>& preorder, int& idx, int left, int right) {
    if(left > right) return nullptr;

    const int currentVal = preorder[idx]; idx++;
    const int currentIdx = inorderIdxMap.at(currentVal);
    TreeNode* newNode = new TreeNode(currentVal);
    newNode->left = buildTreeHelper(inorderIdxMap, preorder, idx, left, currentIdx - 1);
    newNode->right = buildTreeHelper(inorderIdxMap, preorder, idx, currentIdx + 1, right);

    return newNode;
}
TreeNode* buildTree(const std::vector<int>& preorder, const std::vector<int>& inorder) {
    const int n = static_cast<int>(inorder.size());
    std::unordered_map<int, int> inorderIdxMap;
    inorderIdxMap.reserve(n);
    for(int i = 0; i < n; i++) {
        inorderIdxMap[inorder[i]] = i;
    }
    int idx = 0;
    return buildTreeHelper(inorderIdxMap, preorder, idx, 0, n - 1);
}