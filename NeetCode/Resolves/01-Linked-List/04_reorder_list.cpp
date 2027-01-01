ListNode* reverse(ListNode* head) {
    ListNode* revHead = nullptr;
    while(head) {
        ListNode* next = head->next;
        head->next = revHead;
        revHead = head;
        head = next;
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
    slow->next = nullptr; // Detach first half before reversing

    secondHalfHead = reverse(secondHalfHead);

    while(firstHalfHead && secondHalfHead) {
        ListNode* firstHalfHeadNext = firstHalfHead->next;
        ListNode* secondHalfHeadNext = secondHalfHead->next;

        firstHalfHead->next = secondHalfHead;
        secondHalfHead->next = firstHalfHeadNext;

        firstHalfHead = firstHalfHeadNext;
        secondHalfHead = secondHalfHeadNext;
    }
}