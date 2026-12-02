bool isPalindrome(std::string_view s) {
    const int n = static_cast<int>(s.size());
    int left = 0;
    int right = n - 1;

    while(left < right) {
        while((right >= 0) && !std::isalnum(s[right])) right--;
        while((left < n) && !std::isalnum(s[left])) left++;

        if((right < 0) || (left >= n)) break;

        if(std::tolower(s[left]) != std::tolower(s[right])) return false;
        left++;
        right--;
    }
    return true;
}