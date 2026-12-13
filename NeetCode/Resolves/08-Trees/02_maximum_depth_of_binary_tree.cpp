int maxDepth(TreeNode* root) {
    if(!root) return 0;

    int maxRight = 1 + maxDepth(root->right);
    int maxLeft = 1 + maxDepth(root->left);

    return std::max(maxLeft, maxRight);
}