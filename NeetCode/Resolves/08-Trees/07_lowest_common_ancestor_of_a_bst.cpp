TreeNode* lowestCommonAncestor(TreeNode* root, TreeNode* p, TreeNode* q) {
    if(p->val > q->val) return lowestCommonAncestor(root, q, p);

    TreeNode* current = root;
    while(current) {
        if(p->val <= current->val && current->val <= q->val) {
            return current;
        } else if (current->val > q->val) {
            current = current->left;
        } else {
            current = current->right;
        }
    }

    return nullptr;
}