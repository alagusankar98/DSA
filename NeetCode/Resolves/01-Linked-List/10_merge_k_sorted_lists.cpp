ListNode* mergeTwoLists(ListNode* l1, ListNode* l2) {
    ListNode dummyNode;
    ListNode* newList = &dummyNode;

    while(l1 && l2) {
        if(l1->val < l2->val) {
            newList->next = l1;
            l1 = l1->next;
        } else {
            newList->next = l2;
            l2 = l2->next;
        }
        newList = newList->next;
    }
    newList->next = l1 ? l1 : l2;

    return dummyNode.next;
}
ListNode* mergeKLists(const std::vector<ListNode*>& lists) {
    if(lists.empty()) return nullptr;
    std::vector<ListNode*> listCopy(lists);

    while(listCopy.size() > 1) {
        std::vector<ListNode*> mergeLists;
        const size_t n = listCopy.size();
        mergeLists.reserve((n + 1) / 2);
        for(size_t j = 0; j < n; j += 2) {
            if((j + 1) < n) {
                mergeLists.push_back(mergeTwoLists(listCopy[j], listCopy[j + 1]));
            } else {
                mergeLists.push_back(listCopy[j]);
            }
        }
        listCopy = std::move(mergeLists);
    }

    return listCopy.front();
}