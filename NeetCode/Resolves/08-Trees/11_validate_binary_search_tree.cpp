bool bstHelper(TreeNode* root, TreeNode* minNode, TreeNode* maxNode) {
    if(!root) return true;

    if(minNode && root->val <= minNode->val) return false;
    if(maxNode && root->val >= maxNode->val) return false;

    return bstHelper(root->left, minNode, root) && bstHelper(root->right, root, maxNode);
}
bool isValidBST(TreeNode* root) {
    return bstHelper(root, nullptr, nullptr);
}