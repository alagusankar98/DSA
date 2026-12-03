bool isPalindrome(std::string_view s) {
    int left = 0;
    int right = static_cast<int>(s.size()) - 1;

    while(left < right) {
        while((left < right) && (!std::isalnum(s[left]))) left++;
        while((left < right) && (!std::isalnum(s[right]))) right--;
        if(left >= right) break;

        if(std::toupper(s[left]) != std::toupper(s[right])) return false;

        left++;
        right--;
    }
    return true;
}