TreeNode* lowestCommonAncestor(TreeNode* root, const TreeNode* p, const TreeNode* q) {
    if(p->val > q->val) std::swap(p, q);
    
    TreeNode* current = root;
    while(current) {
        if(p->val <= current->val && current->val <= q->val) {
            return current;
        } else if(current->val > q->val) {
            current = current->left;
        } else {
            current = current->right;
        }
    }

    return nullptr;
}