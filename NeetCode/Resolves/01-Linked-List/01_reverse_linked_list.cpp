ListNode* reverseList(ListNode* head) {
    ListNode* revHead = nullptr;
    ListNode* current = head;
    while(current) {
        ListNode* nextNode = current->next;
        current->next = revHead;
        revHead = current;
        current = nextNode;
    }
    return revHead;
}