Node* copyRandomList(Node* head) {
    Node dummyNode(-1);
    Node* newList = &dummyNode;
    std::unordered_map<Node*, Node*> nodeMap;

    Node* current = head;
    while(current) {
        newList->next = new Node(current->val);
        nodeMap[current] = newList->next;
        newList = newList->next;
        current = current->next;
    }

    current = head;
    while(current) {
        if(current->random) {
            nodeMap[current]->random = nodeMap[current->random];
        }
        current = current->next;
    }
    
    return dummyNode.next;
}