std::vector<std::vector<int>> threeSum(const std::vector<int>& nums) {
    std::vector<int> numsCopy(nums);
    std::sort(numsCopy.begin(), numsCopy.end());
    std::vector<std::vector<int>> resultVector;

    const int n = static_cast<int>(numsCopy.size());
    for(int i = 0; i < n; i++) {
        const int anchor = numsCopy[i];
        if(anchor > 0) break;
        if(i > 0 && numsCopy[i] == numsCopy[i - 1]) continue;

        int left = i + 1;
        int right = n - 1;
        while(left < right) {
            const int sum = anchor + numsCopy[left] + numsCopy[right];
            if(sum == 0) {
                resultVector.push_back({anchor, numsCopy[left], numsCopy[right]});
                while((left + 1) < right && numsCopy[left] == numsCopy[left + 1]) left++;
                left++;
                right--;
            } else if (sum < 0) {
                left++;
            } else {
                right--;
            }
        }
    }
    return resultVector;
}