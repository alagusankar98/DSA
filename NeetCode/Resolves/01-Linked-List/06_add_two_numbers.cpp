ListNode* addTwoNumbers(ListNode* l1, ListNode* l2) {
    ListNode dummyNode;
    ListNode* current = &dummyNode;
    int carry = 0;

    while(l1 || l2 || carry) {
        int val1 = l1 ? l1->val : 0;
        int val2 = l2 ? l2->val : 0;
        int sum = val1 + val2 + carry;
        current->next = new ListNode(sum % 10);
        carry = sum / 10;
        current = current->next;
        l1 = l1 ? l1->next : l1;
        l2 = l2 ? l2->next : l2;
    }

    return dummyNode.next;
}