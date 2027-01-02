TreeNode* buildTreeHelper(const std::unordered_map<int, int>& idxMap, const std::vector<int>& preorder, int& i, int left, int right) {
    if(left > right) return nullptr; // (0, 4), (0, 0)

    const int currentNum = preorder[i]; // 3, 9
    const int currentIdx = idxMap.at(currentNum); // 1, 0
    TreeNode* newNode = new TreeNode(currentNum);
    i++; // 1, 2
    newNode->left = buildTreeHelper(idxMap, preorder, i, left, currentIdx - 1);
    newNode->right = buildTreeHelper(idxMap, preorder, i, currentIdx + 1, right);
    return newNode;
}
TreeNode* buildTree(const std::vector<int>& preorder, const std::vector<int>& inorder) {
    const int n = static_cast<int>(inorder.size());
    std::unordered_map<int, int> inorderIdxMap;
    inorderIdxMap.reserve(n);
    for(int i = 0; i < n; i++) {
        inorderIdxMap[inorder[i]] = i;
    }
    int i = 0;
    return buildTreeHelper(inorderIdxMap, preorder, i, 0, n - 1);
}