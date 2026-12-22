TreeNode* buildTreeHelper(const unordered_map<int, int>& idxMap, const std::vector<int>& preorder, int& idx, int left, int right) {
    if(left > right) return nullptr;

    const int currentVal = preorder[idx]; idx++;
    const int currentIdx = idxMap.at(currentVal);
    TreeNode* newNode = new TreeNode(currentVal);
    newNode->left = buildTreeHelper(idxMap, preorder, idx, left, currentIdx - 1);
    newNode->right = buildTreeHelper(idxMap, preorder, idx, currentIdx + 1, right);

    return newNode;
}
TreeNode* buildTree(const std::vector<int>& preorder, const std::vector<int>& inorder) {
    const int n = static_cast<int>(preorder.size());
    std::unordered_map<int, int> idxMap;
    idxMap.reserve(n);
    for(int i = 0; i < n; i++) {
        idxMap[inorder[i]] = i;
    }
    int idx = 0;
    return buildTreeHelper(idxMap, preorder, idx, 0, n - 1);
}