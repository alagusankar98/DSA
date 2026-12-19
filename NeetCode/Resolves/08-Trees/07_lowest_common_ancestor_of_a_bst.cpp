TreeNode* lowestCommonAncestor(TreeNode* root, TreeNode* p, TreeNode* q) {
    if(p->val > q->val) return lowestCommonAncestor(root, q, p);

    // (p-val <= q->val)
    TreeNode* current = root;

    while(current) {
        if(p->val <= current->val && current->val <= q->val) {
            return current;
        } else if (q->val > current->val) {
            // Move right
            current = current->right;
        } else {
            current = current->left;
        }
    }

    return nullptr;
}

// TreeNode* lowestCommonAncestor(TreeNode* root, TreeNode* p, TreeNode* q) {
//     if(p->val > q->val) return lowestCommonAncestor(root, q, p);

//     // (p-val <= q->val)

//     if((p->val <= root->val) && (root->val <= q->val)) return root;

//     // Go left if max val (q->val) is less than current val
//     if(q->val < root->val) return lowestCommonAncestor(root->left, p, q);

//     return lowestCommonAncestor(root->right, p, q);
// }