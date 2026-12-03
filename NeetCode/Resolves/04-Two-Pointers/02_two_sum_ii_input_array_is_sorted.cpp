std::vector<int> twoSum(const std::vector<int>& numbers, int target) {
    const int n = static_cast<int>(numbers.size());
    int left = 0;
    int right = n - 1;
    while(left < right) {
        int delta = numbers[right] + numbers[left] - target;

        if(delta == 0) {
            return {left + 1, right + 1};
        } else if(delta < 0) {
            left++;
        } else {
            right--;
        }
    }
    return {};
}