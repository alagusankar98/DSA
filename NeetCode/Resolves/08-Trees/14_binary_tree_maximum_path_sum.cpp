int maxSumHelper(const TreeNode* root, int& maxSum) {
    if(!root) return 0;

    int maxLeft = std::max(0, maxSumHelper(root->left, maxSum));
    int maxRight = std::max(0, maxSumHelper(root->right, maxSum));
    maxSum = std::max(maxSum, root->val + maxLeft + maxRight);
    return root->val + std::max(maxLeft, maxRight);
}
int maxPathSum(const TreeNode* root) {
    if(!root) return 0;
    int maxSum = std::numeric_limits<int>::min();
    maxSumHelper(root, maxSum);
    return maxSum;
}