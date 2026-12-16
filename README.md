# Singularity

> **Genesis 2.0 · Fintech Track**\
> *Build the market. Then beat it.*

Singularity is a team-built quantitative trading and exchange-simulation
project. It combines a historical NSE market-data research pipeline and
backtester with a simulated exchange environment containing a limit
order book, matching engine, market-making bot, and simulated market
participants.

  Project fact       Detail
  ------------------ ------------------------------------------------
  Track              Genesis 2.0 Fintech
  Team size          3 members
  Planned duration   4 weeks
  Languages          Python and C++
  Repository         https://github.com/RonakChakrawati/singularity
  Status             In development

> **Maintainer note:** This README is a detailed project overview and
> setup guide. Exact build/run commands, dependency versions, and
> directory names must be checked against the current repository before
> being described as verified. Do not leave example commands or
> placeholders presented as tested instructions.

## Contents

1.  [Overview](#1-overview)
2.  [Objectives and Deliverables](#2-objectives-and-deliverables)
3.  [Architecture](#3-architecture)
4.  [Team Responsibilities](#4-team-responsibilities)
5.  [Technology Stack](#5-technology-stack)
6.  [Repository Structure](#6-repository-structure)
7.  [Prerequisites and Setup](#7-prerequisites-and-setup)
8.  [Running the Project](#8-running-the-project)
9.  [Core Components](#9-core-components)
10. [Data and Reproducibility](#10-data-and-reproducibility)
11. [Testing and Validation](#11-testing-and-validation)
12. [Engineering and Contribution
    Workflow](#12-engineering-and-contribution-workflow)
13. [Limitations and Assumptions](#13-limitations-and-assumptions)
14. [Project Status](#14-project-status)
15. [Documentation](#15-documentation)

------------------------------------------------------------------------

## 1. Overview

Singularity explores two related but distinct parts of a trading system:

-   **Research and backtesting:** acquire and validate historical NSE
    price data, investigate a strategy, simulate historical decisions,
    and evaluate performance.
-   **Exchange and execution simulation:** operate a simulated market
    with a limit order book and matching engine, a market-making bot,
    and simulated noise and informed traders.

The research side asks: *How would a strategy have performed under
explicitly defined historical assumptions?*

The execution side asks: *How do orders interact, how are trades
executed, and how does a market-making participant behave under
simulated market conditions?*

These systems are related, but they are not interchangeable. A
successful historical backtest does not by itself prove that the
exchange simulator or market-making bot is correct.

### Intended project outcome

A developer unfamiliar with the project should be able to clone the
repository, follow documented setup instructions, understand the
architecture, reproduce documented runs, inspect tests and validation
evidence, and trace reported metrics back to code, configuration, and
data.

## 2. Objectives and Deliverables

### 2.1 Research and backtesting

The research workstream is responsible for:

-   collecting daily NSE price data for the agreed stock universe;
-   preserving original data and recording source/retrieval information;
-   cleaning and normalizing data;
-   validating symbols, dates, numeric fields, missing sessions,
    duplicates, and OHLC relationships;
-   documenting corporate-action treatment;
-   researching and implementing a baseline strategy;
-   backtesting with explicit timing, position, cash, fill, and
    transaction-cost assumptions;
-   avoiding look-ahead bias;
-   calculating performance metrics;
-   producing a research note with the required statistical evidence.

The team handbook records a requirement for at least 50 NSE stocks,
based on organiser instructions shared with the team. The exact universe
and data-acquisition procedure must follow the organiser's current Git +
Data Guide and applicable data-access terms.

### 2.2 Exchange and execution simulation

The execution workstream is responsible for:

-   defining an order model;
-   maintaining a limit order book;
-   matching compatible buy and sell orders;
-   applying price-time priority;
-   supporting partial fills and cancellation;
-   maintaining order lifecycle states;
-   emitting execution reports;
-   running a market-making bot against simulated participants;
-   applying inventory and risk controls;
-   recording repeatable simulation sessions and results.

### 2.3 Scope discipline

Do not assume that the project requires or permits a live brokerage
integration, paid market-data subscription, production exchange
connection, complex distributed architecture, separate database server,
additional language, or hardware-level HFT optimization. Any such
addition must be justified and checked against organiser instructions,
access, time, and team capacity.

## 3. Architecture

### 3.1 High-level system

``` text
RESEARCH / BACKTESTING
NSE historical prices
  -> raw-data preservation and provenance
  -> cleaning, normalization, validation
  -> strategy signals using information available at decision time
  -> backtester with explicit timing, fills, positions and costs
  -> metrics, confidence interval, plots and research note

EXCHANGE / EXECUTION
Session runner and configuration
  -> market-making bot + simulated noise/informed traders
  -> exchange message interface
  -> C++ matching engine
  -> limit order book
  -> fills / rejections / cancellations
  -> bot cash, inventory, P&L and risk state
  -> session logs and metrics
```

### 3.2 Research data flow

1.  Acquire daily price data for the agreed NSE universe using an
    organiser-permitted method.
2.  Preserve raw files unchanged where permitted.
3.  Record source, retrieval date, symbols, coverage, and relevant
    metadata.
4.  Normalize symbols, dates, columns, numeric types, units, and
    conventions.
5.  Validate duplicates, missing sessions, invalid values, and OHLC
    relationships.
6.  Apply documented cleaning and corporate-action rules.
7.  Generate strategy signals using only information available at
    decision time.
8.  Run the backtester with explicit execution timing, costs, and
    portfolio assumptions.
9.  Calculate metrics and save the exact configuration and outputs.
10. Generate the research note and figures from reproducible results.

### 3.3 Exchange data flow

1.  A participant submits an order through the exchange interface.
2.  The exchange validates the order and records identity and arrival
    sequence.
3.  The order book stores resting orders by side, price, and time
    priority.
4.  The matching engine checks whether an opposing order can execute.
5.  Compatible orders are matched according to the agreed priority and
    execution-price rules.
6.  Quantities and order states are updated.
7.  Fully filled orders and empty price levels are removed.
8.  The exchange returns execution reports and updated state.
9.  The bot updates cash, inventory, P&L, and risk from confirmed
    executions.
10. The session runner records events and calculates session metrics.

**Important:** A submitted order is not necessarily a filled order. Bot
inventory and cash must be updated from confirmed execution reports, not
from order submission alone.

## 4. Team Responsibilities

  -----------------------------------------------------------------------
  Member                  Role                    Primary ownership
  ----------------------- ----------------------- -----------------------
  Member 1                Quant Research Engineer Data pipeline, data
                          (Python)                quality, strategy
                                                  research, backtester,
                                                  analytics, research
                                                  note

  Member 2                Trading Systems         Order model, limit
                          Engineer (C++)          order book, matching
                                                  engine, order
                                                  lifecycle, execution
                                                  reports, C++ tests

  Member 3                Quant Execution         Market-making bot,
                          Engineer (Python +      simulated traders, risk
                          integration)            controls, session
                                                  runner, Python--C++
                                                  integration, end-to-end
                                                  tests
  -----------------------------------------------------------------------

### Member 1 --- Research / Python

-   NSE data acquisition and universe documentation.
-   Raw and processed data management.
-   Data cleaning, normalization, and validation.
-   Corporate-action handling under the agreed methodology.
-   Backtester and baseline strategy.
-   Performance metrics and research note.

### Member 2 --- Exchange / C++

-   C++ order and fill models.
-   Limit order book.
-   Matching engine.
-   Price-time priority.
-   Partial fills and cancellation.
-   Order lifecycle and execution reports.
-   C++ unit and regression tests.

### Member 3 --- Execution / Integration

-   Market-making bot.
-   Noise and informed trader models.
-   Inventory and risk controls.
-   Session runner.
-   Python--C++ communication.
-   End-to-end tests and simulation evidence.

### Independent validation

  Component owner   Validator
  ----------------- -----------
  Member 1          Member 2
  Member 2          Member 3
  Member 3          Member 1

The validator should inspect the change, run documented checks where
possible, record the tested commit, and report actual results.

## 5. Technology Stack

The team handbook recommends using Python for research/orchestration and
C++ for the exchange engine.

  ------------------------------------------------------------------------
  Area                     Team recommendation     Purpose
  ------------------------ ----------------------- -----------------------
  Research/orchestration   Python 3.11+            Data handling,
                                                   backtesting, strategy,
                                                   simulation coordination

  Exchange engine          C++17                   Order book and matching
                                                   engine

  Data handling            pandas, NumPy           Tabular time-series
                                                   processing

  Statistics               SciPy                   Statistical
                                                   calculations and
                                                   confidence intervals

  Charts                   Matplotlib              Equity curves and
                                                   diagnostics

  Initial storage          CSV                     Simple, inspectable
                                                   data exchange

  Optional storage         SQLite                  Only if query/metadata
                                                   needs justify it

  Python environment       `venv`, `pip`           Isolated dependencies

  C++ build                CMake                   Reproducible build
                                                   configuration

  C++ tests                GoogleTest or Catch2    Choose one framework

  Python tests             pytest                  Python unit/integration
                                                   tests

  Python--C++ interface    JSON Lines              Recommended process
                                                   communication
  ------------------------------------------------------------------------

These are team recommendations, not all organiser-mandated technologies.
Confirm actual dependencies and versions in the repository before
treating this as an exact installation specification.

## 6. Repository Structure

The following is an illustrative structure from the team engineering
handbook. The actual repository may differ. Keep this tree synchronized
with the real files; do not create empty folders solely to match it.

``` text
singularity/
├── README.md
├── REFERENCE.md
├── VALIDATION.md
├── requirements.txt
├── .gitignore
├── config/
│   ├── data.yaml
│   ├── backtest.yaml
│   └── exchange.yaml
├── data/
│   ├── raw/
│   └── processed/
├── python/
│   ├── data_pipeline/
│   ├── backtester/
│   ├── strategies/
│   ├── market_maker/
│   ├── simulator/
│   └── analytics/
├── cpp/
│   ├── CMakeLists.txt
│   ├── include/
│   ├── src/
│   └── tests/
├── scripts/
├── tests/
│   ├── integration/
│   └── fixtures/
├── reports/
│   ├── research_note.md
│   └── figures/
└── docs/
    ├── architecture.md
    ├── decisions.md
    └── test_plan.md
```

  -----------------------------------------------------------------------
  Path                                Intended contents
  ----------------------------------- -----------------------------------
  `config/`                           Reproducible configurations

  `data/raw/`                         Original source data, subject to
                                      organiser rules; normally not
                                      committed

  `data/processed/`                   Reproducibly generated cleaned data

  `python/data_pipeline/`             Acquisition, normalization,
                                      validation

  `python/backtester/`                Backtesting engine and accounting

  `python/strategies/`                Strategy logic

  `python/market_maker/`              Market-making bot

  `python/simulator/`                 Simulation orchestration and
                                      participants

  `python/analytics/`                 Metrics and analysis

  `cpp/include/`                      Public C++ headers

  `cpp/src/`                          C++ implementation

  `cpp/tests/`                        C++ tests

  `tests/integration/`                Cross-component tests

  `tests/fixtures/`                   Small deterministic inputs

  `reports/`                          Research outputs and figures

  `docs/`                             Architecture, decisions, and test
                                      plan
  -----------------------------------------------------------------------

## 7. Prerequisites and Setup

Exact tested versions and commands must be confirmed from the current
build files and dependency manifests.

Expected tools based on the recommended stack:

-   Git;
-   Python 3.11 or later;
-   a C++17-compatible compiler;
-   CMake;
-   `pip` and Python `venv`;
-   the selected C++ test framework;
-   Python dependencies listed in `requirements.txt`.

Verify installed tools:

``` bash
git --version
python3 --version
cmake --version
c++ --version
```

### 7.1 Clone the repository

``` bash
git clone https://github.com/RonakChakrawati/singularity.git
cd singularity
```

### 7.2 Create a Python virtual environment

``` bash
python3 -m venv .venv
```

Activate it:

**macOS / Linux**

``` bash
source .venv/bin/activate
```

**Windows PowerShell**

``` powershell
.venv\Scripts\Activate.ps1
```

### 7.3 Install Python dependencies

If `requirements.txt` exists and is current:

``` bash
python -m pip install --upgrade pip
python -m pip install -r requirements.txt
```

If the file does not exist, do not invent a dependency list. Define and
pin the actual dependencies first.

### 7.4 Configure and build C++

The handbook recommends CMake. Confirm the actual source directory and
target names before using these example commands:

``` bash
cmake -S cpp -B build
cmake --build build --config Release
```

If the actual `CMakeLists.txt` is elsewhere or uses different targets,
update this section.

## 8. Running the Project

**The exact runnable entry points and target names must be filled in
after inspecting and testing the current repository.** Do not present
guessed commands as verified.

### 8.1 C++ exchange engine

Document the real configure, build, and test commands here. Example
pattern only:

``` bash
cmake -S <actual-cpp-source-directory> -B <actual-build-directory>
cmake --build <actual-build-directory> --config Release
<actual-test-command>
```

Include expected output from a successful run.

### 8.2 Python research pipeline

Once Member 1's entry points are established, document the exact
command, input files, output paths, schema, units, data source, date
coverage, and rebuild procedure.

Example pattern only:

``` bash
python -m <actual_data_pipeline_module> --config <actual_config_file>
```

### 8.3 Simulation

Once Member 3's session runner is established, document the exact
command, configuration, random seed, session count, participant
settings, output/log directory, and how to reproduce a session.

### 8.4 First successful end-to-end run

Add one complete copyable quick-start sequence after the team has
verified an end-to-end run from a clean clone. Include exact setup,
command, expected output, and links to validation evidence.

## 9. Core Components

### 9.1 Data pipeline

The pipeline should: - acquire the agreed NSE universe using an
organiser-permitted method; - preserve raw data where allowed; - record
provenance and retrieval metadata; - normalize symbols, dates, columns,
and units; - validate missing, duplicate, invalid, and suspicious
rows; - document corporate-action treatment; - produce repeatable
processed-data exports.

Do not silently discard suspicious data. Record cleaning decisions and
their effect.

### 9.2 Backtester

The backtester must make assumptions explicit: - signal calculation
time; - decision time; - execution time; - fill assumptions; - cash and
position accounting; - transaction costs; - portfolio constraints; -
missing-data and corporate-action treatment.

Avoid look-ahead bias: a decision at time `t` must not use information
unavailable at time `t`.

### 9.3 Limit Order Book

A Limit Order Book (LOB) stores active buy and sell limit orders.

-   **Bid:** a buyer's offered price.
-   **Ask:** a seller's requested price.
-   **Best bid:** highest active bid.
-   **Best ask:** lowest active ask.
-   **Spread:** best ask minus best bid.
-   **Price-time priority:** better price first; at equal prices,
    earlier order first.
-   **Partial fill:** only part of an order's quantity executes.
-   **Resting order:** unfilled active quantity waiting in the book.

The team handbook recommends an ordered price-level structure such as
`std::map`, FIFO queues at each price level, an order-ID index such as
`std::unordered_map`, and integer price ticks and quantities.

### 9.4 Matching engine

The matching engine: 1. validates incoming orders; 2. identifies the
best opposing price; 3. checks whether the incoming order is marketable;
4. matches best price first; 5. applies FIFO within a price level; 6.
executes the minimum of the two remaining quantities; 7. updates both
orders; 8. removes fully filled orders and empty levels; 9. rests or
cancels any permitted remainder; 10. emits order-state and fill
information.

Execution-price, time-in-force, self-trade, and remainder policies must
be explicitly agreed and documented.

### 9.5 Market-making bot and simulated traders

The bot observes the permitted market/book state and its inventory, then
decides whether to place, amend, or cancel quotes.

The simulation includes noise traders, informed traders, market-making
decisions, exchange execution, inventory/risk updates, event logs, and
session-level metrics.

The bot updates inventory from confirmed fills, not merely submitted
orders.

## 10. Data and Reproducibility

For each data build or experiment, record as applicable:

-   data source;
-   retrieval date;
-   symbols/universe;
-   date coverage;
-   raw input version or checksum;
-   cleaning and corporate-action assumptions;
-   configuration file;
-   random seed, if applicable;
-   code commit;
-   software/runtime versions;
-   command used;
-   output location.

### Data handling rules

-   Follow the organiser's Git + Data Guide and applicable data-access
    terms.
-   Do not bypass access restrictions or use an unapproved source.
-   Preserve raw source data unchanged when permitted.
-   Keep raw and processed data separate.
-   Do not commit large datasets by default.
-   Never commit credentials or private tokens.
-   Document gaps, assumptions, and limitations.
-   Make rebuilds repeatable.

A result should be reproducible from the exact code commit, input
data/version, configuration, random seed where applicable, documented
command, and recorded environment.

## 11. Testing and Validation

Testing is required at component and system levels.

### 11.1 C++ exchange tests

At minimum, cover: - empty book; - order insertion; - best bid/ask
selection; - non-crossing orders; - marketable orders; - price
priority; - time priority/FIFO; - full fills; - partial fills; -
multiple price levels; - cancellation; - unknown and duplicate IDs; -
invalid orders; - lifecycle transitions; - book invariants; -
deterministic regression sequences.

### 11.2 Python tests

Test data parsing and normalization, schema/data-quality checks,
corporate-action calculations, backtester accounting, strategy timing,
transaction costs, analytics, bot decisions, risk controls, simulation
configuration, and repeatability.

### 11.3 Integration tests

Verify that: - Python can send a valid order request to C++; - C++
returns a structured response; - malformed requests do not crash the
process; - fills and order states are represented consistently; - the
bot updates inventory from actual fills; - the session runner records a
reproducible event sequence; - end-to-end accounting reconciles
submissions, fills, cash, inventory, and P&L.

### 11.4 `VALIDATION.md`

Maintain `VALIDATION.md` at the repository root. For each case,
record: - stable case ID; - behaviour and scope; - acceptance
criteria; - independently established expected result; - exact
command; - observed result; - status (`Not run`, `Pass`, `Fail`, or
`Blocked`); - reviewer and date; - commit ID; - relevant environment and
input version; - log/test-report evidence; - known gaps and next action.

**Do not copy program output into the expected-result column.** Expected
values must be independently calculated or derived from a trusted
reference. Do not mark a test `Pass` until it has actually been run and
checked.

## 12. Engineering and Contribution Workflow

### 12.1 Recommended daily workflow

1.  Short team sync.
2.  Branch from the latest `main`.
3.  Work in a focused feature branch.
4.  Make small commits.
5.  Run relevant tests.
6.  Open a pull request.
7.  Assigned validator independently checks the change.
8.  Record test results and sign-off.
9.  Update README, validation records, and design notes.

### 12.2 Example Git workflow

Use the team's actual branch conventions if they differ.

``` bash
git status
git switch main
git pull
git switch -c feature/short-description

# Make a focused change.

git diff
git status
git add <specific-files>
git commit -m "Add concise description"
git push -u origin feature/short-description
```

Do not stage everything blindly. Do not force-push or rewrite shared
history.

### 12.3 Pull request expectations

A PR should explain: - what changed; - why it changed; - affected
components; - tests run and exact results; - validation evidence; -
known limitations; - interface or documentation changes.

Each member should commit using their own GitHub identity, as specified
in the team plan.

## 13. Limitations and Assumptions

Singularity is a student-built research and simulation system. Do not
describe it as a production exchange or live brokerage system unless
that capability is implemented and approved.

Document applicable limitations, including: - historical data coverage
and source limitations; - survivorship and universe-selection
limitations; - corporate-action assumptions; - liquidity and fill
assumptions in the backtester; - transaction-cost assumptions; -
simplified trader behaviour; - simulation limitations; - unsupported
order types; - self-trade and time-in-force policies; - execution-price
policy; - process/interface limitations; - untested cases and known
defects.

Do not hide limitations to make results look stronger. A documented
limitation is better than an unsupported performance claim.

## 14. Project Status

Keep this table current. Replace status and evidence with actual
repository state; do not leave stale claims.

  -----------------------------------------------------------------------
  Workstream        Owner             Status            Evidence / next
                                                        step
  ----------------- ----------------- ----------------- -----------------
  NSE data pipeline Member 1          Update with       Coverage report
                                      actual status     and reproducible
                                                        build evidence

  Strategy and      Member 1          Update with       Configuration,
  backtester                          actual status     tests, research
                                                        outputs

  C++ order model   Member 2          Update with       Implementation
  and book                            actual status     and unit-test
                                                        evidence

  Matching engine   Member 2          Update with       Matching,
                                      actual status     partial-fill,
                                                        cancellation
                                                        tests

  Market-making bot Member 3          Update with       Bot behaviour and
                                      actual status     risk-control
                                                        evidence

  Python--C++       Member 3 with     Update with       Frozen contract
  integration       Member 2          actual status     and integration
                                                        test

  Session runner    Member 3          Update with       Fixed-seed
  and metrics                         actual status     session evidence

  README and        All members       Update with       Fresh-clone
  validation                          actual status     walkthrough and
                                                        actual test
                                                        records
  -----------------------------------------------------------------------

## 15. Documentation

Maintain these documents as the project develops:

  -----------------------------------------------------------------------
  File                                Purpose
  ----------------------------------- -----------------------------------
  `README.md`                         Project overview, setup, first run,
                                      commands, troubleshooting

  `REFERENCE.md`                      Detailed project context and
                                      instructions for the terminal AI
                                      agent

  `VALIDATION.md`                     Test cases, expected/observed
                                      results, run records, evidence

  `docs/architecture.md`              Component boundaries, data flow,
                                      interfaces

  `docs/decisions.md`                 Important design decisions and
                                      alternatives

  `docs/test_plan.md`                 Component, integration, and
                                      regression test plan

  `reports/research_note.md`          Research method, results, metrics,
                                      limitations
  -----------------------------------------------------------------------

Update documentation alongside code: - command changes require README
and validation updates; - formula changes require independently
recalculated expected results; - new interfaces require architecture
documentation; - test failures require observed output, owner, and next
step; - new assumptions require a written decision or limitation.

Preview Markdown before sharing. Check relative links, code blocks,
tables, and images. A teammate should be able to follow the README from
a fresh clone without verbal instructions.

------------------------------------------------------------------------

## Troubleshooting

  -----------------------------------------------------------------------
  Symptom                             Checks
  ----------------------------------- -----------------------------------
  CMake cannot configure              Confirm CMake version, source
                                      directory, and existence of
                                      `CMakeLists.txt`

  Compiler cannot find a header       Check include paths, target
                                      configuration, and actual file
                                      location

  C++ tests are not discovered        Check test framework setup, CMake
                                      test registration, and build
                                      configuration

  Python cannot import a module       Confirm virtual environment,
                                      dependencies, and working directory

  Data file is missing                Check documented data
                                      acquisition/build step and exact
                                      relative path

  JSON parsing fails                  Inspect a complete request/response
                                      line and verify the protocol schema

  Python process hangs waiting for    Check process lifecycle, newline
  C++                                 framing, flush behaviour,
                                      stdout/stderr separation

  Output differs from expected        Preserve actual output, check
                                      input/config/commit, and
                                      investigate before changing
                                      expected values
  -----------------------------------------------------------------------

For each new issue, record the exact command, error output, environment,
cause if known, and verified resolution.

------------------------------------------------------------------------

## Team and Support

**Project:** Singularity --- Genesis 2.0 Fintech Track\
**Repository:** https://github.com/RonakChakrawati/singularity

For project questions or defects: 1. Check the README and relevant
component documentation. 2. Search existing repository issues. 3. Open
an issue with reproduction steps, expected and actual behaviour,
environment, and relevant logs. 4. Do not include credentials, private
data, or restricted datasets in issue reports.

------------------------------------------------------------------------

**Correctness before cleverness. Reproducibility before claims. Clear
ownership before edits.**
