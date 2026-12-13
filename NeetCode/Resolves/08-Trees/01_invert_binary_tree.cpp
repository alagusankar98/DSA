TreeNode* invertTree(TreeNode* root) {
    std::stack<TreeNode*> treeStack;
    if(root) treeStack.push(root);

    while(!treeStack.empty()) {
        TreeNode* node = treeStack.top(); treeStack.pop();
        std::swap(node->left, node->right);
        if(node->left) treeStack.push(node->left);
        if(node->right) treeStack.push(node->right);
    }
    return root;
}