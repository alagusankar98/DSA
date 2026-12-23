bool subTreeHelper(TreeNode* p, TreeNode* q) {
    if(!p && !q) return true;
    if(!p || !q) return false;

    return (p->val == q->val) && subTreeHelper(p->left, q->left) && subTreeHelper(p->right, q->right);
}
bool isSubtree(TreeNode* root, TreeNode* subRoot) {
    if(!subRoot) return true;

    if(!root) return false; // Main tree ran out before sub tree

    return subTreeHelper(root, subRoot) || isSubtree(root->left, subRoot) || isSubtree(root->right, subRoot);
}