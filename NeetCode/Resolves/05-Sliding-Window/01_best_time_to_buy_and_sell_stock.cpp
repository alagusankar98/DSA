int maxProfit(const std::vector<int>& prices) {
    const int n = static_cast<int>(prices.size());
    int left = 0;
    int right = 0;
    int maxProfitVal = 0;

    while(right < n) {
        if(prices[left] <= prices[right]){
            maxProfitVal = std::max(maxProfitVal, (prices[right] - prices[left]));
            right++;
        } else {
            left = right;
        }
    }

    return maxProfitVal;
}