ListNode* reverseNodes(ListNode* head) {
    ListNode* revHead = nullptr;
    while(head) {
        ListNode* next = head->next;
        head->next = revHead;
        revHead = head;
        head = next;
    }
    return revHead;
}

ListNode* getKthNode(ListNode* head, int k) {
    ListNode* current = head;

    for(int i = 0; i < k && current; i++) {
        current = current->next;
    }

    return current;
}

ListNode* reverseKGroup(ListNode* head, int k) {
    ListNode dummyNode;
    dummyNode.next = head;
    ListNode* prevNodeToCurrentGroup = &dummyNode;

    while(true) {
        // prevNodeToCurrentGroup
        // headCurrentGroup
        // lastNodeCurrentGroup
        // headNextGroup

        ListNode* headCurrentGroup = prevNodeToCurrentGroup->next;
        ListNode* lastNodeCurrentGroup = getKthNode(prevNodeToCurrentGroup, k);

        if(!lastNodeCurrentGroup) break; // Not enough 'k' nodes to reverse

        ListNode* headNextGroup = lastNodeCurrentGroup->next;
        lastNodeCurrentGroup->next = nullptr; // Terminate group before reversing

        ListNode* revHeadCurrentGroup = reverseNodes(headCurrentGroup);
        ListNode* revTailCurrentGroup = headCurrentGroup;

        prevNodeToCurrentGroup->next = revHeadCurrentGroup;
        revTailCurrentGroup->next = headNextGroup;
        prevNodeToCurrentGroup = revTailCurrentGroup;
    }


    return dummyNode.next;
}