std::vector<std::vector<int>> threeSum(const std::vector<int>& nums) {
    std::vector<int> numsCopy(nums);
    std::sort(numsCopy.begin(), numsCopy.end());
    const int n = static_cast<int>(numsCopy.size());

    std::vector<std::vector<int>> resultVector;

    for(int i = 0; i < n; i++) {
        int target = numsCopy[i];
        int left = i + 1;
        int right = n - 1;
        if((i > 0) && numsCopy[i] == numsCopy[i - 1]) continue;
        if(target > 0) break;
        while(left < right) {

            int delta = numsCopy[left] + numsCopy[right] + target;

            if(delta == 0) {
                resultVector.push_back({target, numsCopy[left], numsCopy[right]});
                while(((left + 1) < right) && numsCopy[left] == numsCopy[left + 1]) left++;
                while(((left + 1) < right) && numsCopy[right] == numsCopy[right - 1]) right--;
                right--;
                left++;
            } else if (delta > 0) {
                right--;
            } else {
                left++;
            }
        }
    }
    return resultVector;
}