int maxPathSumHelper(TreeNode* root, int& maxSum) {
    if(!root) return 0;

    int maxLeft = std::max(0, maxPathSumHelper(root->left, maxSum));
    int maxRight = std::max(0, maxPathSumHelper(root->right, maxSum));
    maxSum = std::max(maxSum, (maxLeft + maxRight + root->val));

    return root->val + std::max(maxLeft, maxRight);
}
int maxPathSum(TreeNode* root) {
    if(!root) return 0;
    int maxSum = std::numeric_limits<int>::min();
    maxPathSumHelper(root, maxSum);
    return maxSum;
}