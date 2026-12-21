void print(TreeNode* root) {
    if(!root) return;

    print(root->left);
    std::cout << root->val << "  ";
    print(root->right);
}
int kthSmallest(TreeNode* root, int& k) {
    if(!root) return std::numeric_limits<int>::min();

    if(int returnVal = kthSmallest(root->left, k); returnVal != std::numeric_limits<int>::min()) return returnVal;
    if(--k == 0) return root->val;
    if(int returnVal = kthSmallest(root->right, k); returnVal != std::numeric_limits<int>::min()) return returnVal;

    return std::numeric_limits<int>::min();
}