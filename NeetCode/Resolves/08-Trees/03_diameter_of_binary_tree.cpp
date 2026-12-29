int diameterHelper(const TreeNode* root, int& diameter) {
    if(!root) return 0;

    int maxLeft = diameterHelper(root->left, diameter);
    int maxRight = diameterHelper(root->right, diameter);
    diameter = std::max(diameter, (maxLeft + maxRight));

    return 1 + std::max(maxLeft, maxRight);
}
int diameterOfBinaryTree(const TreeNode* root) {
    int diameter = 0;
    diameterHelper(root, diameter);
    return diameter;
}