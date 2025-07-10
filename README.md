# Real-Time Market Data Pipeline

A high-performance, multithreaded market data pipeline written in C++17. Designed for trading systems, it ingests simulated exchange feeds, normalizes them into a unified format, maintains live order books, rolling tick windows, and OHLC bar aggregation — all at microsecond-level latencies.

## Architecture

```
┌──────────────────┐     SPSC Queue     ┌──────────────────────────────────────┐
│  Feed Ingestion  │ ──────────────────► │  Normalization & Processing Thread   │
│     Thread       │   (lock-free,       │                                      │
│                  │    65K slots)        │  ┌────────────┐  ┌───────────────┐  │
│  CsvFeedSource   │                     │  │ Normalizer  │─►│ OrderBook     │  │
│  SyntheticFeed   │                     │  └────────────┘  │ Builder       │  │
│                  │                     │        │         └───────────────┘  │
└──────────────────┘                     │        ▼                            │
                                         │  ┌────────────┐  ┌───────────────┐  │
                                         │  │  Rolling    │  │ OHLC Builder  │  │
                                         │  │  Window     │  │ (1s / 1min)   │  │
                                         │  │  Store      │  └───────────────┘  │
                                         │  └────────────┘                     │
                                         │        │                            │
                                         │        ▼                            │
                                         │  ┌────────────┐                     │
                                         │  │ Event Sinks │ (CSV logger, etc.) │
                                         │  └────────────┘                     │
                                         └──────────────────────────────────────┘
```

The pipeline consists of four layers:

1. **Feed Adapters** — pluggable feed sources (`IFeedSource`) that emit raw events (trades, quotes, L2 book updates). Ships with a CSV reader and a synthetic generator (random walk prices, Poisson arrivals).
2. **Normalizer** — transforms raw payloads into a unified internal representation (`TradeEvent`, `L1QuoteEvent`, `L2UpdateEvent`) with symbol resolution via `SymbolMapper`.
3. **Aggregation & Windowing** — `OrderBookBuilder` maintains sorted order books from L1/L2 events; `RollingWindowStore` keeps the last 4096 trades/quotes per instrument in ring buffers; `OHLCBuilder` aggregates trades into configurable-duration bars.
4. **Persistence** — pluggable `IEventSink` interface with a `CsvEventSink` implementation. Designed so TimescaleDB/QuestDB backends can be added later.

## Performance

Benchmarked on a single machine with 5M synthetic events:

| Metric | Value |
|---|---|
| **Throughput** | ~1.7M events/sec |
| **Normalization latency (avg)** | ~130 ns |
| **Normalization latency (p99)** | ~210 ns |
| **Book update latency (avg)** | ~40 ns |
| **Book update latency (p99)** | ~120 ns |

## Building

Requirements: C++17 compiler (GCC 9+ / Clang 10+), CMake 3.16+, pthreads. Google Test is fetched automatically.

```bash
mkdir build && cd build
cmake ..
cmake --build . -j$(nproc)
```

This produces three binaries:

- `market_data_pipeline` — main application
- `benchmark` — throughput and latency benchmark
- `unit_tests` / `integration_tests` — test suites

## Usage

### Synthetic data (default)

```bash
./market_data_pipeline --synthetic 5000000
```

### Read from a CSV file

```bash
./market_data_pipeline --csv ../data/sample_ticks.csv
```

### Enable logging and OHLC output

```bash
./market_data_pipeline --synthetic 1000000 \
    --log output_ticks.csv \
    --ohlc-1s --ohlc-1m \
    --ohlc-log output_bars.csv
```

### Run benchmarks

```bash
./benchmark            # default 5M events
./benchmark 10000000   # custom count
```

### Run tests

```bash
cd build
ctest --output-on-failure
# or directly:
./unit_tests
./integration_tests
```

## Project Structure

```
├── CMakeLists.txt
├── include/
│   ├── config/          # InstrumentConfig, SymbolMapper
│   ├── core/            # types.hpp, events.hpp, spsc_queue.hpp
│   ├── feed/            # IFeedSource, CsvFeedSource, SyntheticFeedSource
│   ├── normalize/       # Normalizer
│   ├── book/            # OrderBookSnapshot, OrderBookBuilder
│   ├── window/          # CircularBuffer<T,N>, RollingWindowStore
│   ├── ohlc/            # OHLCBuilder
│   ├── sink/            # IEventSink, CsvEventSink
│   └── pipeline/        # Pipeline (two-threaded orchestrator)
├── src/                 # Implementation files + main + benchmark
├── tests/
│   ├── unit/            # 32 unit tests
│   └── integration/     # 5 integration tests
└── data/
    ├── sample_ticks.csv
    └── instruments.json
```

## Data Formats

### Input CSV format

```
venue,venue_symbol,type,timestamp_ns,payload
1,AAPL,T,1000000000000000000,150.25,100
1,AAPL,Q,1000000000000001000,150.20,150.30,500,600
1,AAPL,B,1000000000000003000,1,150.10,300
```

- **T** (Trade): payload = `price,quantity`
- **Q** (Quote/L1): payload = `bid,ask,bid_size,ask_size`
- **B** (Book/L2): payload = `is_bid(0/1),price,size`

### Output CSV fields

Tick log: `timestamp_ns,instrument_id,venue,type,price,size,bid,ask,bid_size,ask_size,is_bid`

OHLC log: `instrument_id,start_ts,end_ts,open,high,low,close,volume`

## Extending

- **Add a new feed source**: implement `IFeedSource::next()` to emit `RawFeedEvent` structs.
- **Add a new persistence backend**: implement `IEventSink::on_event()` (e.g. for TimescaleDB or QuestDB).
- **Subscribe to normalized events**: attach additional consumers to the processing pipeline alongside the book builder and window store.
