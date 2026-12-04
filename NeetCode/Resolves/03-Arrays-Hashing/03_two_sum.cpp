std::vector<int> twoSum(const std::vector<int>& numbers, int target) {
    const int n = static_cast<int>(numbers.size());
    int left = 0;
    int right = n - 1;

    while(left < right) {
        int delta = target - (numbers[right] + numbers[left]);
        if(delta == 0) {
            return {left + 1, right + 1};
        } else if(delta < 0) {
            right --;
        } else {
            left++;
        }
    }

    return {};
}