bool isPalindrome(std::string_view s) {
    const int n = static_cast<int>(s.size());
    int left = 0;
    int right = n - 1;

    while(left < right) {
        while((left < right) && !std::isalnum(static_cast<unsigned char>(s[left]))) left++;
        while((left < right) && !std::isalnum(static_cast<unsigned char>(s[right]))) right--;

        if(left >= right) break;

        if( std::toupper(static_cast<unsigned char>(s[left])) != std::toupper(static_cast<unsigned char>(s[right])) ) return false;
        left++;
        right--;
    }

    return true;
}