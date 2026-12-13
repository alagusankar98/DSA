int balancedHelper(TreeNode* root) {
    if(!root) return 0;

    if(int leftDepth = balancedHelper(root->left); leftDepth != -1) {
        if(int rightDepth = balancedHelper(root->right); rightDepth != -1) {
            if(std::abs(leftDepth - rightDepth) > 1) return -1;
            return 1 + std::max(leftDepth, rightDepth);
        }
    }
    return -1;
}
bool isBalanced(TreeNode* root) {
    if(!root) return true;
    return balancedHelper(root) != -1;
}