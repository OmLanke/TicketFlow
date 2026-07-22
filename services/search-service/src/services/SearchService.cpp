#include "SearchService.h"
#include "../algorithms/Levenshtein.h"
#include "../algorithms/Ngram.h"
#include "../utils/Logger.h"
#include "../utils/Metrics.h"
#include "../utils/Tracer.h"
#include <algorithm>
#include <ranges>
#include <sstream>
#include <cctype>

SearchService::SearchService(std::shared_ptr<SearchIndex> index,
                              std::shared_ptr<SearchRepository> repo,
                              std::shared_ptr<KafkaProducer> producer)
    : index_(std::move(index)), repo_(std::move(repo)), producer_(std::move(producer)) {}

SearchResults SearchService::search(const std::string& query, size_t limit, size_t offset) {
    Tracer::Span span;
    
    SearchResults results;
    results.page = offset / limit;
    results.pageSize = limit;
    
    if (query.empty()) return results;
    
    Metrics::instance().incrementSearchQueries("fulltext");
    
    auto docLengths = index_->getDocLengths();
    auto scoredDocs = index_->getBM25().rank(query, index_->getInvertedIndex(), docLengths);
    
    if (scoredDocs.empty()) {
        auto queryTokens = index_->getInvertedIndex().tokenize(query);
        std::vector<std::string> dictionary;
        for (const auto& event : index_->getAllEvents()) {
            auto tokens = index_->getInvertedIndex().tokenize(event.title + " " + event.description);
            for (const auto& t : tokens) {
                if (t.size() > 2) dictionary.push_back(t);
            }
        }
        std::ranges::sort(dictionary);
        dictionary.erase(std::unique(dictionary.begin(), dictionary.end()), dictionary.end());
        
        for (const auto& token : queryTokens) {
            if (token.size() <= 2) continue;
            
            auto corrections = Levenshtein::getCorrections(token, dictionary, 3, 2);
            for (const auto& [word, _] : corrections) {
                results.suggestions.push_back(word);
            }
            
            if (scoredDocs.empty()) {
                auto ngrams = Ngram::findSimilar(token, dictionary, 0.25, 5);
                for (const auto& [word, _] : ngrams) {
                    results.suggestions.push_back(word);
                }
                
                if (!results.suggestions.empty()) {
                    std::string correctedQuery = query;
                    for (const auto& suggestion : results.suggestions) {
                        scoredDocs = index_->getBM25().rank(suggestion, index_->getInvertedIndex(), docLengths);
                        if (!scoredDocs.empty()) break;
                    }
                }
            }
        }
    }
    
    auto allEvents = index_->getAllEvents();
    std::unordered_map<std::string, Event> eventMap;
    for (const auto& e : allEvents) {
        eventMap[e.id] = e;
    }
    
    results.total = scoredDocs.size();
    
    auto queryTokens = index_->getInvertedIndex().tokenize(query);
    std::erase_if(queryTokens, [](const std::string& t) { return t.size() <= 1; });
    
    for (size_t i = offset; i < scoredDocs.size() && results.results.size() < limit; ++i) {
        const auto& scored = scoredDocs[i];
        auto eventIt = eventMap.find(scored.docId);
        if (eventIt == eventMap.end()) continue;
        
        SearchResult sr;
        sr.event = eventIt->second;
        sr.score = scored.score;
        sr.matchedTerms = queryTokens;
        sr.highlight = generateHighlight(sr.event, queryTokens);
        results.results.push_back(std::move(sr));
    }
    
    repo_->saveTrendingQuery(query, "");
    
    Metrics::instance().setIndexSize(index_->size());
    
    Logger::info("Search completed", {
        {"query", query},
        {"results", results.results.size()},
        {"total", results.total}
    });
    
    if (producer_) {
        producer_->sendEvent("ticketflow.search.performed", {
            {"query", query},
            {"resultCount", results.total}
        });
    }
    
    return results;
}

std::vector<std::string> SearchService::autocomplete(const std::string& prefix, size_t limit) {
    Metrics::instance().incrementSearchQueries("autocomplete");
    
    auto suggestions = index_->getTrie().searchPrefix(prefix, limit);
    
    std::vector<std::string> result;
    result.reserve(suggestions.size());
    for (const auto& [word, _] : suggestions) {
        result.push_back(word);
    }
    
    Logger::info("Autocomplete", {{"prefix", prefix}, {"suggestions", result.size()}});
    return result;
}

std::vector<std::string> SearchService::trending(size_t limit) {
    Metrics::instance().incrementSearchQueries("trending");
    
    return repo_->getTrendingQueries(limit);
}

void SearchService::indexEvent(const Event& event) {
    index_->indexEvent(event);
    repo_->saveEvent(event);
}

void SearchService::removeEvent(const std::string& eventId) {
    index_->removeEvent(eventId);
    repo_->deleteEvent(eventId);
}

void SearchService::handleEventCreated(const json& eventData) {
    auto event = Event::fromJson(eventData);
    indexEvent(event);
    Logger::info("Handled event.created", {{"eventId", event.id}});
}

void SearchService::handleEventUpdated(const json& eventData) {
    auto event = Event::fromJson(eventData);
    if (index_->contains(event.id)) {
        indexEvent(event);
    }
    Logger::info("Handled event.updated", {{"eventId", event.id}});
}

void SearchService::handleEventDeleted(const json& eventData) {
    std::string eventId;
    if (eventData.contains("id")) eventId = eventData["id"].get<std::string>();
    else if (eventData.contains("eventId")) eventId = eventData["eventId"].get<std::string>();
    
    if (!eventId.empty()) {
        removeEvent(eventId);
        Logger::info("Handled event.deleted", {{"eventId", eventId}});
    }
}

void SearchService::rebuildIndex() {
    auto events = repo_->getAllEvents();
    index_->rebuildFromEvents(events);
    Logger::info("Index rebuilt from database", {{"count", events.size()}});
}

std::string SearchService::generateHighlight(const Event& event, const std::vector<std::string>& terms) {
    std::string text = event.title + " " + event.description;
    if (terms.empty()) return text.substr(0, 200);
    
    std::string lower = text;
    std::ranges::transform(lower, lower.begin(), [](unsigned char c) { return std::tolower(c); });
    
    size_t firstPos = std::string::npos;
    for (const auto& term : terms) {
        auto pos = lower.find(term);
        if (pos != std::string::npos && pos < firstPos) {
            firstPos = pos;
        }
    }
    
    if (firstPos == std::string::npos) return text.substr(0, 200);
    
    auto start = firstPos > 50 ? firstPos - 50 : 0;
    auto length = std::min(text.size() - start, size_t(200));
    
    return text.substr(start, length);
}
