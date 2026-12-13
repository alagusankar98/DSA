int maxDepth(TreeNode* root) {
    if(!root) return 0;

    return std::max(1 + maxDepth(root->left), 1 + maxDepth(root->right));
}
int diameterOfBinaryTree(TreeNode* root) {
    if(!root) return 0;

    int maxRight = maxDepth(root->right);
    int maxLeft = maxDepth(root->left);

    return std::max(maxRight + maxLeft, std::max(diameterOfBinaryTree(root->right), diameterOfBinaryTree(root->left)));
}