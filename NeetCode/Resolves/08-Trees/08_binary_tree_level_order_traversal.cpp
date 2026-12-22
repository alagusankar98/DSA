std::vector<std::vector<int>> levelOrder(TreeNode* root) {
    std::vector<std::vector<int>> resultVector;
    std::vector<TreeNode*> currentLevel;

    if(root) currentLevel.push_back(root);

    while(!currentLevel.empty()) {
        std::vector<TreeNode*> nextLevel;
        std::vector<int> levelValues;
        levelValues.reserve(currentLevel.size());
        for(TreeNode* node : currentLevel) {
            levelValues.push_back(node->val);
            if(node->left) nextLevel.push_back(node->left);
            if(node->right) nextLevel.push_back(node->right);
        }
        resultVector.push_back(std::move(levelValues));
        currentLevel = std::move(nextLevel);
    }

    return resultVector;
}

// std::vector<std::vector<int>> levelOrder(TreeNode* root) {
//     std::vector<std::vector<int>> resultVector;
//     std::queue<TreeNode*> treeQueue;

//     if(root) treeQueue.push(root);

//     while(!treeQueue.empty()) {
//         const std::size_t levelSize = treeQueue.size();
//         std::vector<int> levelValues;
//         levelValues.reserve(levelSize);
//         for(std::size_t i = 0; i < levelSize; i++) {
//             TreeNode* node = treeQueue.front(); treeQueue.pop();
//             levelValues.push_back(node->val);
//             if(node->left) treeQueue.push(node->left);
//             if(node->right) treeQueue.push(node->right);
//         }
//         resultVector.push_back(std::move(levelValues));
//     }

//     return resultVector;
// }