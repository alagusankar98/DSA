bool compareTrees(TreeNode* p, TreeNode* q) {
    if(!p && !q) return true;
    if(!p || !q) return false;

    return (p->val == q->val) && compareTrees(p->left, q->left) && compareTrees(p->right, q->right);
}

int maxDepth(TreeNode* root) {
    if(!root) return 0;

    return 1 + std::max(maxDepth(root->left), maxDepth(root->right));
}

int subTreeHelper(TreeNode* root, TreeNode* subRoot, const int subTreeHeight, bool& result) {
    if(!root || result) return 0;

    int currentHeight = 1 + std::max(subTreeHelper(root->left, subRoot, subTreeHeight, result), subTreeHelper(root->right, subRoot, subTreeHeight, result));

    if(currentHeight == subTreeHeight) {
        if(compareTrees(root, subRoot)) result = true;
    }

    return currentHeight;
}

bool isSubtree(TreeNode* root, TreeNode* subRoot) {
    if(!subRoot) return true;
    const int subTreeHeight = maxDepth(subRoot);
    bool result = false;
    subTreeHelper(root, subRoot, subTreeHeight, result);
    return result;
}

// bool isSubtreeHelper(TreeNode* p, TreeNode* q) {
//     if (!p && !q) return true; // Both nodes ran out
//     if (!p || !q) return false; // One tree ran out wheras the other didn't

//     return (p->val == q->val) && isSubtreeHelper(p->left, q->left) && isSubtreeHelper(p->right, q->right);
// }
// int maxDepth(TreeNode* root) {
//     if(!root) return 0;

//     return 1 + std::max(maxDepth(root->left), maxDepth(root->right));
// }

// int helperFunction(TreeNode* root, TreeNode* subRoot, const int subTreeHeight, bool& result) {
//     if(!root || result) return 0;

//     int rootMaxDepth = 1 + std::max(helperFunction(root->left, subRoot, subTreeHeight, result), helperFunction(root->right, subRoot, subTreeHeight, result));

//     if(rootMaxDepth == subTreeHeight) {
//         if (isSubtreeHelper(root, subRoot)) result = true;
//     }

//     return rootMaxDepth;
// }

// bool isSubtree(TreeNode* root, TreeNode* subRoot) {
//     if(!subRoot) return true; // sub tree ran out after all checks

//     const int subTreeHeight = maxDepth(subRoot);
//     bool result = false;
//     helperFunction(root, subRoot, subTreeHeight, result);
//     return result;
// }