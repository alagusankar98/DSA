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
void reorderList(ListNode* head) {
    ListNode dummyNode;
    dummyNode.next = head;

    ListNode* slow = &dummyNode;
    ListNode* fast = slow;

    while(fast && fast->next) {
        slow = slow->next;
        fast = fast->next->next;
    }

    ListNode* nextGroupHead = slow->next;
    slow->next = nullptr;
    ListNode* currentGroupHead = head;
    nextGroupHead = reverseNodes(nextGroupHead);

    while(currentGroupHead && nextGroupHead) {
        ListNode* currentGroupNext = currentGroupHead->next;
        ListNode* nextGroupNext = nextGroupHead->next;

        currentGroupHead->next = nextGroupHead;
        nextGroupHead->next = currentGroupNext;

        currentGroupHead = currentGroupNext;
        nextGroupHead = nextGroupNext;
    }
}