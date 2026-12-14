int maxDepthHelper(TreeNode* root, int& diameter) {
    if(!root) return 0;

    int maxDepthLeft = maxDepthHelper(root->left, diameter);
    int maxDepthRight = maxDepthHelper(root->right, diameter);
    diameter = std::max(diameter, (maxDepthLeft + maxDepthRight));

    return 1 + std::max(maxDepthLeft, maxDepthRight);
}
int diameterOfBinaryTree(TreeNode* root) {
    int diameter = 0;
    maxDepthHelper(root, diameter);
    return diameter;
}