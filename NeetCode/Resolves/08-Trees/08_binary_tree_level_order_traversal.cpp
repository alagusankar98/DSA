std::vector<std::vector<int>> levelOrder(TreeNode* root) {
    std::vector<std::vector<int>> resultVector;
    std::vector<TreeNode*> currentLevel;
    if(root) currentLevel.push_back(root);

    while(!currentLevel.empty()) {
        std::vector<int> levelValues;
        levelValues.reserve(currentLevel.size());
        std::vector<TreeNode*> nextLevel;
        for(const auto& currentNode : currentLevel) {
            levelValues.push_back(currentNode->val);
            if(currentNode->left) nextLevel.push_back(currentNode->left);
            if(currentNode->right) nextLevel.push_back(currentNode->right);
        }
        currentLevel = std::move(nextLevel);
        resultVector.push_back(std::move(levelValues));
    }

    return resultVector;
}