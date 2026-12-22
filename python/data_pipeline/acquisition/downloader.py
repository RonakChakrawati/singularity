
import os
import time
from pathlib import Path
import pandas as pd
import yfinance as yf

# ==========================================
# CONFIGURATION
# ==========================================

REPO_ROOT = Path(__file__).resolve().parents[3]

INPUT_FILE = REPO_ROOT / "data" / "raw" / "companies.csv"
RAW_FOLDER = REPO_ROOT / "data" / "raw"
PROCESSED_FOLDER = REPO_ROOT / "data" / "processed"

START_DATE = "2021-12-19"
END_DATE = None  # Automatically downloads up to the latest available data

# ==========================================
# CREATE FOLDERS
# ==========================================

os.makedirs(RAW_FOLDER, exist_ok=True)
os.makedirs(PROCESSED_FOLDER, exist_ok=True)

# ==========================================
# READ COMPANY CSV
# ==========================================

if not os.path.exists(INPUT_FILE):
    raise FileNotFoundError(
        f"{INPUT_FILE} not found. Place it in the project folder."
    )

companies = pd.read_csv(INPUT_FILE)

# Automatically identify ticker column
possible_columns = ["ticker", "symbol", "company"]

ticker_column = next(
    (col for col in companies.columns
     if col.strip().lower() in possible_columns),
    None
)

if ticker_column is None:
    raise ValueError(
        "CSV must contain a column named ticker, symbol, or company."
    )

tickers = (
    companies[ticker_column]
    .dropna()
    .astype(str)
    .str.strip()
    .str.upper()
    .drop_duplicates()
    .tolist()
)

# Add NSE suffix if not already present
tickers = [
    ticker if "." in ticker else ticker + ".NS"
    for ticker in tickers
]

print(f"\nTotal companies found: {len(tickers)}")

# ==========================================
# DOWNLOAD HISTORICAL DATA
# ==========================================

all_data = []
failed_downloads = []

for index, ticker in enumerate(tickers, start=1):

    print("\n" + "=" * 55)
    print(f"Downloading {index}/{len(tickers)}: {ticker}")

    try:

        stock = yf.Ticker(ticker)

        df = stock.history(
            start=START_DATE,
            end=END_DATE,
            interval="1d",
            auto_adjust=False,
            actions=False
        )

        if df.empty:
            print(f"FAILED: No data available for {ticker}")
            failed_downloads.append(ticker)
            continue

        # Remove timezone from index
        df.index = pd.to_datetime(df.index).tz_localize(None)

        # Select required columns
        df = df[[
            "Open",
            "High",
            "Low",
            "Close",
            "Volume"
        ]].copy()

        # Format dataset
        df = df.reset_index()

        df = df.rename(columns={
            "Date": "date",
            "Datetime": "date",
            "Open": "open",
            "High": "high",
            "Low": "low",
            "Close": "close",
            "Volume": "volume"
        })

        df["ticker"] = ticker.replace(".NS", "")

        df = df[[
            "date",
            "ticker",
            "open",
            "high",
            "low",
            "close",
            "volume"
        ]]

        # Save individual CSV
        filename = ticker.replace(".NS", "") + ".csv"

        historical_dir = os.path.join(RAW_FOLDER, "Historical")
        os.makedirs(historical_dir, exist_ok=True)

        output_path = os.path.join(
            historical_dir,
            filename
        )

        df.to_csv(
            output_path,
            index=False,
            float_format="%.4f"
        )

        all_data.append(df)

        print(f"SUCCESS: {len(df)} trading records")
        print(f"First date: {df['date'].min()}")
        print(f"Last date:  {df['date'].max()}")
        print(f"Saved: {output_path}")

    except Exception as e:

        print(f"ERROR downloading {ticker}: {e}")
        failed_downloads.append(ticker)

    time.sleep(1)

# ==========================================
# COMBINE ALL COMPANIES
# ==========================================

if all_data:

    combined_df = pd.concat(
        all_data,
        ignore_index=True
    )

    combined_df["date"] = pd.to_datetime(
        combined_df["date"]
    ).dt.strftime("%Y-%m-%d")

    combined_df = combined_df.sort_values(
        by=["ticker", "date"]
    )

    combined_df = combined_df[
        ["date", "ticker", "open", "high", "low", "close", "volume"]
    ]

    combined_path = os.path.join(
        PROCESSED_FOLDER,
        "prices.csv"
    )

    combined_df.to_csv(
        combined_path,
        index=False,
        float_format="%.4f"
    )

    print("\n" + "=" * 55)
    print("COMBINED DATASET CREATED")
    print("=" * 55)

    print(f"Total records: {len(combined_df)}")
    print(f"Companies downloaded: {combined_df['ticker'].nunique()}")
    print(f"First date: {combined_df['date'].min()}")
    print(f"Last date: {combined_df['date'].max()}")

    print(f"\nSaved at: {combined_path}")

else:
    print("No company data was successfully downloaded.")

# ==========================================
# DOWNLOAD REPORT
# ==========================================

print("\n" + "=" * 55)
print("FINAL DOWNLOAD REPORT")
print("=" * 55)

print(f"Total companies: {len(tickers)}")
print(f"Successful: {len(all_data)}")
print(f"Failed: {len(failed_downloads)}")

if failed_downloads:
    print("\nFailed tickers:")
    for ticker in failed_downloads:
        print(ticker)

    pd.DataFrame({
        "failed_ticker": failed_downloads
    }).to_csv(
        os.path.join(PROCESSED_FOLDER, "failed_downloads.csv"),
        index=False
    )

print("\nDOWNLOAD PROCESS COMPLETED")
