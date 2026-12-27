bool subTreeHelper(const TreeNode* p, const TreeNode* q) {
    if(!p && !q) return true;
    if(!p || !q) return false;

    return (p->val == q->val) && subTreeHelper(p->left, q->left) && subTreeHelper(p->right, q->right);
}
bool isSubtree(const TreeNode* root, const TreeNode* subRoot) {
    if(!subRoot) return true;
    if(!root) return false;

    return subTreeHelper(root, subRoot) || isSubtree(root->left, subRoot) || isSubtree(root->right, subRoot);
}