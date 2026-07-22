# Search Service

## Responsibility

The Search Service provides full-text search over the event catalog. It maintains its own read model via Kafka (CQRS), never querying the Event Service directly.

- Consumes event lifecycle events (`event.created`, `event.updated`, `event.deleted`) to build a local search index.
- Implements BM25 ranking, inverted index, Levenshtein autocomplete, trie-based prefix search, and n-gram fuzzy matching.
- Exposes search and autocomplete endpoints through the Gateway.
- Publishes `ticketflow.search.performed` for analytics.

## Technology Stack

| Component | Technology |
|---|---|
| Language | C++23 |
| Framework | Drogon |
| Database | PostgreSQL `ticketflow_search` |
| Kafka | librdkafka |
| Search Algorithms | BM25, InvertedIndex, Levenshtein, Ngram, Trie |
| Build | CMake 3.25 + vcpkg |
| Testing | GTest |
| Metrics | prometheus-cpp |
| Tracing | OpenTelemetry-cpp |
| Logging | spdlog |

## Endpoints

| Method | Path | Description |
|---|---|---|
| GET | `/health` | Health check |
| GET | `/api/search/events?q={query}` | Full-text search |
| GET | `/api/search/autocomplete?q={prefix}` | Autocomplete suggestions |
