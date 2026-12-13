int maxDepth(TreeNode* root, int& diameter) {
    if(!root) return 0;

    int maxLeft = maxDepth(root->left, diameter);
    int maxRight = maxDepth(root->right, diameter);
    diameter = std::max(diameter, maxLeft + maxRight);
    return 1 + std::max(maxLeft, maxRight);
}
int diameterOfBinaryTree(TreeNode* root) {
    int diameter = 0;
    maxDepth(root, diameter);
    return diameter;
}