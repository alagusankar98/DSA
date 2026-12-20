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
    slow->next = nullptr; // Cut off first half
    ListNode* revHead = nullptr;
    while(secondHalfHead) {
        ListNode* next = secondHalfHead->next;
        secondHalfHead->next = revHead;
        revHead = secondHalfHead;
        secondHalfHead = next;
    }

    ListNode* current = head;
    while(current && revHead) {
        ListNode* firstHalfNextNode = current->next;
        ListNode* secondHalfNextNode = revHead->next;

        current->next = revHead;
        revHead->next = firstHalfNextNode;

        current = firstHalfNextNode;
        revHead = secondHalfNextNode;
    }

    // if(current) current->next = revHead;
}