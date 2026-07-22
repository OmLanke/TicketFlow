#include <gtest/gtest.h>
#include "../services/SearchService.h"
#include "../services/SearchIndex.h"
#include "../repositories/SearchRepository.h"
#include "../kafka/KafkaProducer.h"
#include "../config/Config.h"
#include <memory>

class SearchServiceTest : public ::testing::Test {
protected:
    std::shared_ptr<SearchIndex> index;
    std::shared_ptr<SearchService> service;
    
    void SetUp() override {
        index = std::make_shared<SearchIndex>();
        auto repo = std::make_shared<SearchRepository>(
            "postgresql://postgres:postgres@localhost:5432/ticketflow_search_test");
        auto producer = std::make_shared<KafkaProducer>("localhost:9093");
        service = std::make_shared<SearchService>(index, repo, producer);
    }
};

TEST_F(SearchServiceTest, IndexAndSearch) {
    Event event;
    event.id = "test-1";
    event.title = "Summer Music Festival";
    event.description = "A great music festival with multiple artists";
    event.category = "music";
    event.tags = {"music", "festival", "summer"};
    event.city = "Austin";
    event.status = "active";
    event.popularityScore = 8.5;
    
    service->indexEvent(event);
    EXPECT_EQ(service->indexSize(), 1);
}

TEST_F(SearchServiceTest, EmptyQuery) {
    auto results = service->search("");
    EXPECT_TRUE(results.results.empty());
}

TEST_F(SearchServiceTest, Autocomplete) {
    Event event;
    event.id = "test-2";
    event.title = "Summer Jazz Night";
    event.description = "Jazz performance";
    event.category = "music";
    event.tags = {"jazz", "music"};
    event.city = "Austin";
    event.status = "active";
    
    service->indexEvent(event);
    
    auto suggestions = service->autocomplete("sum");
    EXPECT_FALSE(suggestions.empty());
}

TEST_F(SearchServiceTest, RemoveEvent) {
    Event event;
    event.id = "test-3";
    event.title = "Rock Concert";
    event.description = "Rock music event";
    event.status = "active";
    
    service->indexEvent(event);
    EXPECT_EQ(service->indexSize(), 1);
    
    service->removeEvent("test-3");
    EXPECT_EQ(service->indexSize(), 0);
}
