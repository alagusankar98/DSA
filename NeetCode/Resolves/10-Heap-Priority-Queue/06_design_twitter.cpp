class Twitter {
private:
    using TimeTweetPair = std::pair<std::size_t, int>;
    std::unordered_map<int, std::unordered_set<int>> m_followersMap;
    std::unordered_map<int, std::vector<TimeTweetPair>> m_tweetVectorMap;
    std::size_t m_time;
    const std::size_t m_maxTweets;
public:
    Twitter() : m_followersMap({}), m_tweetVectorMap({}), m_time(0), m_maxTweets(10) {}
    
    void postTweet(int userId, int tweetId) {
        m_tweetVectorMap[userId].emplace_back(m_time, tweetId);
        m_time++;
    }
    
    std::vector<int> getNewsFeed(int userId) const {

        // Collect userIds to query tweets for (user + followers)
        std::vector<int> relevantUsers;
        if(auto it = m_followersMap.find(userId); it != m_followersMap.end()) {
            relevantUsers.reserve(it->second.size() + 1);
            relevantUsers.assign(it->second.begin(), it->second.end());
        }
        relevantUsers.push_back(userId);

        // Query latest tweet from all relevant user list
        struct UserContext {
            std::size_t time;
            int userId;
            int tweetId;
            int latestTimeTweetPairIdx;
        };
        auto UserContextCompareGreater = [](const UserContext& a, const UserContext& b) {
            return a.time > b.time;
        };

        std::vector<UserContext> vec;
        vec.reserve(m_maxTweets);
        std::priority_queue<UserContext, std::vector<UserContext>, decltype(UserContextCompareGreater)> minHeap(UserContextCompareGreater, std::move(vec));
        for(const int user : relevantUsers) {
            if(auto it = m_tweetVectorMap.find(user); it != m_tweetVectorMap.end()) {
                // Get latest tweet from each user
                const int latestTimeTweetPairIdx = static_cast<int>(it->second.size()) - 1;
                const std::size_t currentTweetTime = it->second.back().first;
                const int currentTweetId = it->second.back().second;
                if(minHeap.size() < m_maxTweets) {
                    minHeap.emplace(currentTweetTime, user, currentTweetId, latestTimeTweetPairIdx);
                } else if(currentTweetTime > minHeap.top().time) {
                    minHeap.pop();
                    minHeap.emplace(currentTweetTime, user, currentTweetId, latestTimeTweetPairIdx);
                }
            }
        }

        auto UserContextCompareLess = [](const UserContext& a, const UserContext& b) {
            return a.time < b.time;
        };
        std::vector<UserContext> vecMax;
        vecMax.reserve(minHeap.size());
        std::priority_queue<UserContext, std::vector<UserContext>, decltype(UserContextCompareLess)> maxHeap(UserContextCompareLess, std::move(vecMax));

        while(!minHeap.empty()) {
            maxHeap.emplace(minHeap.top());
            minHeap.pop();
        }

        std::vector<int> tweetList;
        tweetList.reserve(m_maxTweets);
        while(!maxHeap.empty() && (tweetList.size() < m_maxTweets)) {
            auto [_, authorId, tweetId, latestTimeTweetPairIdx] = maxHeap.top(); maxHeap.pop();
            tweetList.push_back(tweetId);

            if(latestTimeTweetPairIdx > 0) {
                // More tweets from this userId still exist
                const auto& tweetVector = m_tweetVectorMap.at(authorId);
                const int nextTweetIdx = latestTimeTweetPairIdx - 1;
                const std::size_t nextTweetTime = tweetVector[nextTweetIdx].first;
                const int nextTweetId = tweetVector[nextTweetIdx].second;
                maxHeap.emplace(nextTweetTime, authorId, nextTweetId, nextTweetIdx);
            }
        }

        return tweetList;
    }
    
    void follow(int followerId, int followeeId) {
        if(followerId != followeeId) m_followersMap[followerId].insert(followeeId);
    }
    
    void unfollow(int followerId, int followeeId) {
        if(auto it = m_followersMap.find(followerId); it != m_followersMap.end()) {
            it->second.erase(followeeId);
        }
    }
};