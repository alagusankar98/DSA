int heightHelper(TreeNode* root) {
    if(!root) return 0;

    if(int maxLeft = heightHelper(root->left); maxLeft != -1) {
        if(int maxRight = heightHelper(root->right); maxRight != -1) {
            if(std::abs(maxLeft - maxRight) > 1) return -1;
            return 1 + std::max(maxLeft, maxRight);
        }
    }
    return -1;
}
bool isBalanced(TreeNode* root) {
    return (heightHelper(root) != -1);
}