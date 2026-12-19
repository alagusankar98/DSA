bool isSubtreeHelper(TreeNode* p, TreeNode* q) {
    if (!p && !q) return true; // Both nodes ran out
    if (!p || !q) return false; // One tree ran out wheras the other didn't

    return (p->val == q->val) && isSubtreeHelper(p->left, q->left) && isSubtreeHelper(p->right, q->right);
}
bool isSubtree(TreeNode* root, TreeNode* subRoot) {
    if(!subRoot) return true; // sub tree ran out after all checks

    if(!root) return false; // Main tree ran our when subtree didn't

    // Check if current node and subroot match. If not proceed to searching across root's left & right
    return isSubtreeHelper(root, subRoot) || isSubtree(root->left, subRoot) || isSubtree(root->right, subRoot);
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