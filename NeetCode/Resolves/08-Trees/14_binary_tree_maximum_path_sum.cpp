int maxSumHelper(TreeNode* root, int& maxSum) {
    if(!root) return 0;

    int leftSum = maxSumHelper(root->left, maxSum);
    int rightSum = maxSumHelper(root->right, maxSum);
    maxSum = std::max(maxSum, (root->val + std::max(0,leftSum) + std::max(0,rightSum)));

    return root->val + std::max(0, std::max(leftSum, rightSum));
}
int maxPathSum(TreeNode* root) {
    if(!root) return 0;
    int maxSum = std::numeric_limits<int>::min();
    maxSumHelper(root, maxSum);
    return maxSum;
}