int balancedHelper(TreeNode* root) {
    if(!root) return 0;

    if(int maxRight = balancedHelper(root->right); maxRight != -1) {
        if(int maxLeft = balancedHelper(root->left); maxLeft != -1) {
            if(std::abs(maxLeft - maxRight) > 1) return -1;
            return 1 + std::max(maxLeft, maxRight);
        }
    }
    return -1;
}
bool isBalanced(TreeNode* root) {
    return (balancedHelper(root) != -1);
}