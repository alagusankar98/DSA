class Twitter {
private:
    using TimeTweetIdPair = std::pair<int, int>;
    std::unordered_map<int, std::vector<TimeTweetIdPair>> m_tweetMap;
    std::unordered_map<int, std::unordered_set<int>> m_followersMap;
    const std::size_t m_numberOfTweets;
    int m_tweetTime;
public:
    Twitter() : m_tweetMap({}), m_followersMap({}), m_numberOfTweets(10), m_tweetTime(0) {
        
    }
    
    void postTweet(int userId, int tweetId) {
        m_tweetMap[userId].emplace_back(m_tweetTime, tweetId);
        m_tweetTime++;
    }
    
    std::vector<int> getNewsFeed(int userId) {
        if(auto followeesIt = m_followersMap.find(userId); followeesIt != m_followersMap.end()) {
            auto& followeesList = followeesIt->second;
            std::vector<TimeTweetIdPair> vec;
            vec.reserve(10);
            std::priority_queue<TimeTweetIdPair, std::vector<TimeTweetIdPair>, std::greater<TimeTweetIdPair>> minHeap(std::greater<TimeTweetIdPair>{}, std::move(vec));

            for(const int followee : followeesList) {
                if(auto tweetIt = m_tweetMap.find(followee); tweetIt != m_tweetMap.end()) {
                    for(const auto& timeTweet : tweetIt->second) {
                        if(minHeap.size() < m_numberOfTweets) {
                            minHeap.emplace(timeTweet);
                        } else if(timeTweet.first > minHeap.top().first) {
                            minHeap.pop();
                            minHeap.emplace(timeTweet);
                        }
                    }
                }
            }

            std::vector<int> resultVector;
            resultVector.reserve(minHeap.size());
            while(!minHeap.empty()) {
                resultVector.push_back(minHeap.top().second);
                minHeap.pop();
            }
            return resultVector;
        }
        return {};
    }
    
    void follow(int followerId, int followeeId) {
        m_followersMap[followerId].insert(followeeId);
    }
    
    void unfollow(int followerId, int followeeId) {
        m_followersMap[followerId].erase(followeeId);
    }
};