class Twitter {
private:
    using TimeTweetIdPair = std::pair<std::size_t, int>;
    std::unordered_map<int, std::unordered_set<int>> m_followeesMap;
    std::unordered_map<int, std::vector<TimeTweetIdPair>> m_tweetListMap;
    std::size_t m_time = 0;
    static constexpr std::size_t kMaxTweets = 10;
public:
    Twitter() {}
    
    void postTweet(int userId, int tweetId) {
        m_tweetListMap[userId].emplace_back(m_time, tweetId);
        m_time++;
    }
    
    std::vector<int> getNewsFeed(int userId) const {
        
        struct TweetContext {
            std::size_t time;
            int tweetId;
            int authorId;
            int idxFromEnd;
        };

        auto TweetContextLess = [](const TweetContext& a, const TweetContext& b) {
            return a.time < b.time;
        };

        std::priority_queue<TweetContext, std::vector<TweetContext>, decltype(TweetContextLess)> maxHeap(TweetContextLess);

        auto InsertTweetFromBack = [this, &maxHeap](const int authorId, const int idxFromBack) {
            if(auto it = m_tweetListMap.find(authorId); it != m_tweetListMap.end()) {
                const int idxFromStart = static_cast<int>(it->second.size()) - idxFromBack - 1;
                if(idxFromStart >= 0) {
                    const std::size_t currentTime = it->second[idxFromStart].first;
                    const int tweetId = it->second[idxFromStart].second;
                    maxHeap.emplace(currentTime, tweetId, authorId, idxFromBack);
                }
            }
        };

        // Gather latest tweet from user in maxHeap
        InsertTweetFromBack(userId, 0);
        // Gather latest tweets from user's followees
        if(auto it = m_followeesMap.find(userId); it != m_followeesMap.end()) {
            for(const int followeeId : it->second) {
                InsertTweetFromBack(followeeId, 0);
            }
        }

        std::vector<int> tweetList;
        tweetList.reserve(kMaxTweets);
        while((tweetList.size() < kMaxTweets) && !maxHeap.empty()) {
            auto [_, tweetId, authorId, idxFromEnd] = maxHeap.top(); maxHeap.pop();
            tweetList.push_back(tweetId);

            InsertTweetFromBack(authorId, idxFromEnd + 1);
        }

        return tweetList;
    }
    
    void follow(int followerId, int followeeId) {
        if(followerId != followeeId) m_followeesMap[followerId].insert(followeeId); 
    }
    
    void unfollow(int followerId, int followeeId) {
        if(auto it = m_followeesMap.find(followerId); it != m_followeesMap.end()) {
            it->second.erase(followeeId);
        }
    }
};