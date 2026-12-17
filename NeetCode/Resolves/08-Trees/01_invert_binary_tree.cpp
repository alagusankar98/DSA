TreeNode* invertTree(TreeNode* root) {
    if(!root) return nullptr;

    std::swap(root->left, root->right);

    root->left = invertTree(root->left);
    root->right = invertTree(root->right);

    return root;
}