const TreeNode* kthSmallestHelper(const TreeNode* root, int& k) {
    if(!root) return nullptr;

    if(const TreeNode* findNode = kthSmallestHelper(root->left, k); findNode != nullptr) return findNode;
    
    if(--k == 0) return root;

    return kthSmallestHelper(root->right, k);
}
int kthSmallest(const TreeNode* root, int k) {
    const TreeNode* findNode = kthSmallestHelper(root, k);
    return findNode ? findNode->val : -1;
}