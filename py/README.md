# Member 1 – Quant Research Engineer

## Overview

This component is responsible for historical NSE market-data acquisition, data processing, validation, quantitative research, backtesting and statistical evaluation in GENESIS 2.0.

## Responsibilities

- Stock universe selection.
- Historical market-data acquisition.
- Data normalization and cleaning.
- Corporate-action adjustments.
- Data-quality validation.
- Backtesting engine.
- Baseline trading strategy.
- Statistical performance evaluation.

## Project Structure

- research/: Sampling and research documentation.
- acquisition/: Historical data downloading.
- preprocessing/: Data cleaning and normalization.
- validation/: Data-quality checks.
- backtesting/: Historical trading simulation.
- strategies/: Trading strategies.
- evaluation/: Performance and risk metrics.
- outputs/: Research results.
- tests/: Automated tests.

## Input

- NIFTY 500 constituent data.
- Stock-sector classification.
- Historical daily NSE market data.
- Corporate-action information.

## Output

- universe.csv
- sector_allocation.csv
- prices.csv
- Coverage report.
- Data-quality report.
- Backtesting results.
- Statistical performance report.

## Data Format

date,ticker,open,high,low,close,volume

## Environment Setup

Install Python dependencies:

pip install -r requirements.txt

## Running Tests

pytest member1_research/tests/

## Data and Reproducibility

Record data sources, retrieval dates, sampling seed, adjustment conventions and execution configurations.

## Limitations

Document missing observations, source discrepancies, survivorship bias and other research limitations.

## Validation

See VALIDATION.md for test procedures, results and independent reviewer sign-off.# Member 1 – Quant Research Engineer

## Overview

This component is responsible for historical NSE market-data acquisition, data processing, validation, quantitative research, backtesting and statistical evaluation in GENESIS 2.0.

## Responsibilities

- Stock universe selection.
- Historical market-data acquisition.
- Data normalization and cleaning.
- Corporate-action adjustments.
- Data-quality validation.
- Backtesting engine.
- Baseline trading strategy.
- Statistical performance evaluation.

## Project Structure

- research/: Sampling and research documentation.
- acquisition/: Historical data downloading.
- preprocessing/: Data cleaning and normalization.
- validation/: Data-quality checks.
- backtesting/: Historical trading simulation.
- strategies/: Trading strategies.
- evaluation/: Performance and risk metrics.
- outputs/: Research results.
- tests/: Automated tests.

## Input

- NIFTY 500 constituent data.
- Stock-sector classification.
- Historical daily NSE market data.
- Corporate-action information.

## Output

- universe.csv
- sector_allocation.csv
- prices.csv
- Coverage report.
- Data-quality report.
- Backtesting results.
- Statistical performance report.

## Data Format

date,ticker,open,high,low,close,volume

## Environment Setup

Install Python dependencies:

pip install -r requirements.txt

## Running Tests

pytest member1_research/tests/

## Data and Reproducibility

Record data sources, retrieval dates, sampling seed, adjustment conventions and execution configurations.

## Limitations

Document missing observations, source discrepancies, survivorship bias and other research limitations.

## Validation

See VALIDATION.md for test procedures, results and independent reviewer sign-off.