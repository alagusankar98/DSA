std::vector<int> rightSideView(TreeNode* root) {
    std::vector<int> resultVector;
    std::vector<TreeNode*> currentLevel;
    if(root) currentLevel.push_back(root);

    while(!currentLevel.empty()) {
        std::vector<TreeNode*> nextLevel;
        resultVector.push_back((currentLevel.back())->val); // Store last node's value for this level
        for(TreeNode* currentNode : currentLevel) {
            if(currentNode->left) nextLevel.push_back(currentNode->left);
            if(currentNode->right) nextLevel.push_back(currentNode->right);
        }
        currentLevel = std::move(nextLevel);
    }

    return resultVector;
}