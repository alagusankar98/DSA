std::pair<Node*, bool> addOrGetNode(int nodeVal, std::unordered_map<int, Node*>& nodeMap) {
        // Insert entry if doesn't exist
    auto [it, isSuccess] = nodeMap.try_emplace(nodeVal);
    // If insertion happened (entry didn't exist before), assign new node
    if(isSuccess) it->second = new Node(nodeVal);
    return {it->second, isSuccess};
}

Node* cloneGraph(const Node* node) {
    if(!node) return nullptr;

    std::vector<const Node*> nodeQueue;
    std::unordered_map<int, Node*> nodeMap;

    auto [rootNode, _] = addOrGetNode(node->val, nodeMap);
    nodeQueue.push_back(node);

    while(!nodeQueue.empty()) {
        const Node* origNode = nodeQueue.back(); nodeQueue.pop_back();
        auto [copyNode, _] = addOrGetNode(origNode->val, nodeMap);
        copyNode->neighbors.reserve(origNode->neighbors.size());

        for(const Node* origNeighborNode : origNode->neighbors) {
            if(!origNeighborNode) continue;

            auto [copyNeighborNode, isNew] = addOrGetNode(origNeighborNode->val, nodeMap);
            if(isNew) nodeQueue.push_back(origNeighborNode);
            copyNode->neighbors.push_back(copyNeighborNode);
        }
    }
    return rootNode;
}