void reorderList(ListNode* head) {
    ListNode dummyNode;
    dummyNode.next = head;

    ListNode* firstHalfHead = head;

    // Starting at dummyNode makes sure 'slow' points to node before second half after done
    ListNode* slow = &dummyNode;
    ListNode* fast = &dummyNode;

    while(fast && fast->next) {
        slow = slow->next;
        fast = fast->next->next;
    }

    // slow points to node before second half head
    ListNode* secondHalfHead = slow->next;
    slow->next = nullptr; // Detach first half

    // Reverse second half
    ListNode* secondHalfRevHead = nullptr;
    while(secondHalfHead) {
        ListNode* nextNode = secondHalfHead->next;
        secondHalfHead->next = secondHalfRevHead;
        secondHalfRevHead = secondHalfHead;
        secondHalfHead = nextNode;
    }

    // Merge first half and reversed second half
    while(firstHalfHead && secondHalfRevHead) {
        ListNode* firstNext = firstHalfHead->next;
        ListNode* secondNext = secondHalfRevHead->next;

        firstHalfHead->next = secondHalfRevHead;
        secondHalfRevHead->next = firstNext;

        firstHalfHead = firstNext;
        secondHalfRevHead = secondNext;
    }

    // return dummyNode.next;
}