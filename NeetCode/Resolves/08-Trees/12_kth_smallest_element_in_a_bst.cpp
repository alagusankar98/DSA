TreeNode* kthSmallestNode(TreeNode* root, int& k) {
    if(!root) return nullptr;

    if(TreeNode* kthNode = kthSmallestNode(root->left, k)) return kthNode;

    if(--k == 0) return root;

    return kthSmallestNode(root->right, k);
}
int kthSmallest(TreeNode* root, int k) {
    TreeNode* smallestNode = kthSmallestNode(root, k);
    return smallestNode ? smallestNode->val : -1;
}