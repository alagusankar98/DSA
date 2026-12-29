std::vector<std::vector<int>> levelOrder(const TreeNode* root) {
    std::vector<std::vector<int>> resultVector;

    std::queue<const TreeNode*> treeQueue;
    if(root) treeQueue.push(root);

    while(!treeQueue.empty()) {
        const std::size_t queueSize = treeQueue.size();
        std::vector<int> levelVector;
        levelVector.reserve(queueSize);
        for(std::size_t i = 0; i < queueSize; i++) {
            const TreeNode* node = treeQueue.front(); treeQueue.pop();
            levelVector.push_back(node->val);
            if(node->left) treeQueue.push(node->left);
            if(node->right) treeQueue.push(node->right);
        }
        resultVector.push_back(std::move(levelVector));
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