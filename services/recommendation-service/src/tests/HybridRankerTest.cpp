#include <gtest/gtest.h>
#include "../algorithms/HybridRanker.h"
#include "../algorithms/PopularityRanker.h"
#include "../services/ContentBasedFilter.h"
#include "../services/CollaborativeFilter.h"
#include "../models/Event.h"
#include "../models/UserProfile.h"
#include "../models/Interaction.h"

class HybridRankerTest : public ::testing::Test {
protected:
    std::vector<Event> events;
    UserProfile profile;
    std::vector<Interaction> interactions;
    ContentBasedFilter contentFilter;
    CollaborativeFilter collabFilter;
    PopularityRanker popularityRanker;

    void SetUp() override {
        Event e1; e1.id = "1"; e1.title = "Rock Concert"; e1.category = "music";
        e1.tags = {"rock", "live"}; e1.popularityScore = 9.0; e1.status = "active";
        events.push_back(e1);

        Event e2; e2.id = "2"; e2.title = "Jazz Night"; e2.category = "music";
        e2.tags = {"jazz", "live"}; e2.popularityScore = 7.0; e2.status = "active";
        events.push_back(e2);

        Event e3; e3.id = "3"; e3.title = "Art Exhibition"; e3.category = "art";
        e3.tags = {"art", "exhibition"}; e3.popularityScore = 5.0; e3.status = "active";
        events.push_back(e3);

        profile.userId = "user1";
        profile.preferredCategory = "music";
        profile.preferredTags = {"rock"};

        Interaction i1; i1.userId = "user1"; i1.eventId = "1"; i1.interactionType = "booking"; i1.weight = 3.0;
        interactions.push_back(i1);
        Interaction i2; i2.userId = "user2"; i2.eventId = "2"; i2.interactionType = "booking"; i2.weight = 3.0;
        interactions.push_back(i2);
        Interaction i3; i3.userId = "user2"; i3.eventId = "1"; i3.interactionType = "booking"; i3.weight = 2.0;
        interactions.push_back(i3);

        contentFilter.buildIndex(events);
        collabFilter.buildMatrix(interactions);
    }
};

TEST_F(HybridRankerTest, BasicRanking) {
    HybridRanker ranker(0.3, 0.4, 0.3);
    auto results = ranker.rank("user1", events, profile, interactions,
                                contentFilter, collabFilter, popularityRanker, 5);
    EXPECT_FALSE(results.empty());
    EXPECT_LE(results.size(), 5);
}

TEST_F(HybridRankerTest, PopularEventsRanked) {
    HybridRanker ranker(1.0, 0.0, 0.0);
    auto results = ranker.rank("user1", events, profile, interactions,
                                contentFilter, collabFilter, popularityRanker, 5);
    EXPECT_FALSE(results.empty());
    EXPECT_EQ(results[0].event.id, "1");
    EXPECT_EQ(results[0].reason, "popular");
}

TEST_F(HybridRankerTest, DiversityRanking) {
    HybridRanker ranker(0.3, 0.4, 0.3);
    auto results = ranker.rankWithDiversity("user1", events, profile, interactions,
                                             contentFilter, collabFilter, popularityRanker, 3, 0.3);
    EXPECT_FALSE(results.empty());
    EXPECT_LE(results.size(), 3);
}

TEST_F(HybridRankerTest, EmptyEvents) {
    HybridRanker ranker(0.3, 0.4, 0.3);
    auto results = ranker.rank("user1", {}, profile, interactions,
                                contentFilter, collabFilter, popularityRanker, 5);
    EXPECT_TRUE(results.empty());
}
