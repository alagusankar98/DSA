ListNode* reverseNodes(ListNode* head) {
    ListNode* revHead = nullptr;
    while(head) {
        ListNode* nextNode = head->next;
        head->next = revHead;
        revHead = head;
        head = nextNode;
    }
    return revHead;
}
void reorderList(ListNode* head) {
    ListNode dummyNode;
    dummyNode.next = head;

    ListNode* slow = &dummyNode;
    ListNode* fast = slow;

    while(fast && fast->next) {
        slow = slow->next;
        fast = fast->next->next;
    }

    ListNode* secondHalfHead = slow->next;
    slow->next = nullptr; // Cut off first and second half

    secondHalfHead = reverseNodes(secondHalfHead); // Reverse second half
    ListNode* firstHalfHead = head;

    while(firstHalfHead && secondHalfHead) {
        ListNode* firstHalfNextNode = firstHalfHead->next;
        ListNode* secondHalfNextNode = secondHalfHead->next;

        firstHalfHead->next = secondHalfHead;
        secondHalfHead->next = firstHalfNextNode;

        firstHalfHead = firstHalfNextNode;
        secondHalfHead = secondHalfNextNode;
    }
}