const TreeNode* kthSmallestNode(const TreeNode* root, int& k) {
    if(!root) return nullptr;

    if (const TreeNode* smallNode = kthSmallestNode(root->left, k)) return smallNode;
    if(--k == 0) return root;
    
    return kthSmallestNode(root->right, k);
}
int kthSmallest(TreeNode* root, int k) {
    const TreeNode* node = kthSmallestNode(root, k);
    return node ? node->val : -1;
}