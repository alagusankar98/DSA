Node* copyRandomList(Node* head) {
    Node dummyNode(-1);
    Node* current = head;
    Node* newList = &dummyNode;
    std::unordered_map<Node*, Node*> randomNodeMap;

    while(current) {
        Node* newNode = new Node(current->val);
        randomNodeMap[current] = newNode;
        newList->next = newNode;
        newList = newList->next;
        current = current->next;
    }

    current = head;
    while(current) {
        Node* oldRandomNode = current->random;
        if(oldRandomNode) {
            randomNodeMap[current]->random = randomNodeMap[oldRandomNode];
        }
        current = current->next;
    }

    return dummyNode.next;
}