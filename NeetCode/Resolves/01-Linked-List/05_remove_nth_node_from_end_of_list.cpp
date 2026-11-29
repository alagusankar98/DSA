ListNode* removeNthFromEnd(ListNode* head, int n) {
    ListNode dummyNode;
    dummyNode.next = head;

    ListNode* current = head;
    for(int i = 0; i < n; i++) {
        current = current->next;
    }

    ListNode* prevNodeToTarget = &dummyNode;
    while(current) {
        prevNodeToTarget = prevNodeToTarget->next;
        current = current->next;
    }

    ListNode* nodeToDelete = prevNodeToTarget->next;
    prevNodeToTarget->next = nodeToDelete->next;
    delete nodeToDelete;

    return dummyNode.next;
}