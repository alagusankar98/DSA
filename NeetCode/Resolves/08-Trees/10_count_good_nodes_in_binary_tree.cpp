int countGoodNodes(TreeNode* root, int currentMax) {
    if(!root) return 0;

    currentMax = std::max(currentMax, root->val);
    return (root->val >= currentMax) + countGoodNodes(root->left, currentMax) + countGoodNodes(root->right, currentMax);
}
int goodNodes(TreeNode* root) {
    return countGoodNodes(root, std::numeric_limits<int>::min());
}