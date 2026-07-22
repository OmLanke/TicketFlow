# Recommendation Service

## Responsibility

The Recommendation Service provides personalised event recommendations. It consumes bookings, searches, and events to maintain recommendation projections.

- Consumes booking, search, and event lifecycle events to build user interaction profiles.
- Implements collaborative filtering, content-based filtering, and a hybrid ranker.
- Maintains popularity scores and similarity matrices in PostgreSQL.
- Publishes no Kafka events — it is a read-model consumer only.

## Technology Stack

| Component | Technology |
|---|---|
| Language | C++23 |
| Framework | Drogon |
| Database | PostgreSQL `ticketflow_recommendations` |
| Kafka | librdkafka |
| Build | CMake 3.25 + vcpkg |
| Testing | GTest |
| Metrics | prometheus-cpp |
| Tracing | OpenTelemetry-cpp |
| Logging | spdlog |

## Endpoints

| Method | Path | Description |
|---|---|---|
| GET | `/health` | Health check |
| GET | `/api/recommendations/user/{userId}` | Personalised recommendations |
| GET | `/api/recommendations/popular` | Trending/popular events |
| GET | `/api/recommendations/similar/{eventId}` | Similar events |
