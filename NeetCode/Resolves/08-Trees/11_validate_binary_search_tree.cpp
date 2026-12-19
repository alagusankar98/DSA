bool bstHelper(TreeNode* root, double minVal, double maxVal) {
    if(!root) return true;

    return (root->val > minVal && root->val < maxVal) && bstHelper(root->left, minVal, root->val) && bstHelper(root->right, root->val, maxVal);
}
bool isValidBST(TreeNode* root) {
    return bstHelper(root, std::numeric_limits<double>::lowest(), std::numeric_limits<double>::max());
}