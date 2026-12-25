ListNode* reverse(ListNode* head) {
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

    ListNode* firstHalfHead = head;
    ListNode* secondHalfHead = slow->next;
    slow->next = nullptr;
    secondHalfHead = reverse(secondHalfHead); // Reverse second half

    while(firstHalfHead && secondHalfHead) {
        ListNode* firstHalfHeadNext = firstHalfHead->next;
        ListNode* secondHalfHeadNext = secondHalfHead->next;

        firstHalfHead->next = secondHalfHead;
        secondHalfHead->next = firstHalfHeadNext;

        firstHalfHead = firstHalfHeadNext;
        secondHalfHead = secondHalfHeadNext;
    }
}