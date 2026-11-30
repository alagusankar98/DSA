ListNode* reverseNodes(ListNode* head) {
    ListNode* current = head;
    ListNode* prevNode = nullptr;
    while(current) {
        ListNode* nextNode = current->next;
        current->next = prevNode;
        prevNode = current;
        current = nextNode;
    }
    return prevNode;
}

ListNode* reverseKGroup(ListNode* head, int k) {
    ListNode dummyNode;
    dummyNode.next = head;

    // Need four nodes
    // Node before Group - prevNodeToGroup
    // Head of Group to be reversed - currentGroupHead (next node to prevNodeToGroup)
    // Reversed Head of Group - currentGroupLastNode (Last node in current Group)
    // Node after Group - nextGroupNode (next node to currentGroupLastNode)

    ListNode* prevNodeToGroup = &dummyNode;
    while(true) {
        ListNode* currentGroupHead = prevNodeToGroup->next;
        ListNode* currentGroupLastNode = prevNodeToGroup;
        // Traverse 'k' nodes from 'prevNodeToGroup'
        for(int i = 0; i < k && currentGroupLastNode; i++) {
            currentGroupLastNode = currentGroupLastNode->next;
        }

        if(!currentGroupLastNode) break; // Not enough nodes to reverse

        // Update links
        ListNode* nextGroupNode = currentGroupLastNode->next;
        currentGroupLastNode->next = nullptr; // Unlink current group's last node

        // currentGroupLastNode is the reversed group head
        currentGroupLastNode = reverseNodes(currentGroupHead);
        prevNodeToGroup->next = currentGroupLastNode;
        currentGroupHead->next = nextGroupNode;
        prevNodeToGroup = currentGroupHead;
    }

    return dummyNode.next;
}