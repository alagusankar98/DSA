std::vector<int> twoSum(const std::vector<int>& numbers, int target) {
    const int n = static_cast<int>(numbers.size());
    int left = 0;
    int right = n - 1;

    while(left < right) {
        const int sum = numbers[left] + numbers[right];

        if(sum == target) {
            return {left + 1, right + 1};
        } else if (sum < target) {
            while(((left + 1) < right) && (numbers[left] == numbers[left + 1])) left++;
            left++;
        } else {
            while(((left + 1) < right) && (numbers[right] == numbers[right - 1])) right--;
            right--;
        }
    }
    return {};
}