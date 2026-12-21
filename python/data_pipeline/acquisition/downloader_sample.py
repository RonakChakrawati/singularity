
import yfinance as yf
import pandas as pd
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[3]
DEFAULT_OUTPUT_DIR = REPO_ROOT / "data" / "raw"


def download_stock_data(
    ticker,
    period="5y",
    output_dir=None
):

    ticker = ticker.upper()
    yahoo_ticker = ticker + ".NS"

    print(f"\nDownloading {ticker} from Yahoo Finance...")

    try:
        # Download five years of daily historical data
        stock = yf.Ticker(yahoo_ticker)

        df = stock.history(
            period=period,
            interval="1d",
            auto_adjust=False,
            actions=False
        )

        if df.empty:
            print(f"ERROR: No data received for {ticker}")
            return None

        # Reset date index
        df = df.reset_index()

        # Handle date column
        date_column = "Date" if "Date" in df.columns else "Datetime"

        # Select required columns
        df = df[
            [
                date_column,
                "Open",
                "High",
                "Low",
                "Close",
                "Volume"
            ]
        ]

        # Rename columns
        df = df.rename(columns={
            date_column: "date",
            "Open": "open",
            "High": "high",
            "Low": "low",
            "Close": "close",
            "Volume": "volume"
        })

        # Standardize date
        df["date"] = (
            pd.to_datetime(df["date"], utc=True)
            .dt.strftime("%Y-%m-%d")
        )

        # Add ticker
        df["ticker"] = ticker

        # Convert numeric columns
        numeric_columns = [
            "open", "high", "low", "close", "volume"
        ]

        for col in numeric_columns:
            df[col] = pd.to_numeric(
                df[col], errors="coerce"
            )

        # Remove invalid rows
        df = df.dropna(
            subset=["date"] + numeric_columns
        )

        # Volume should be integer
        df["volume"] = df["volume"].astype("int64")

        # Remove duplicate dates, if any
        df = df.drop_duplicates(
            subset=["date", "ticker"]
        )

        # Sort chronologically
        df = df.sort_values("date").reset_index(drop=True)

        # Exact project schema
        df = df[
            [
                "date",
                "ticker",
                "open",
                "high",
                "low",
                "close",
                "volume"
            ]
        ]

        # Create output directory
        output_path = Path(output_dir) if output_dir is not None else DEFAULT_OUTPUT_DIR
        output_path.mkdir(parents=True, exist_ok=True)

        # Save CSV
        file_path = output_path / f"{ticker.lower()}_original.csv"

        df.to_csv(
            file_path,
            index=False,
            encoding="utf-8"
        )

        # Verification
        print("\nDOWNLOAD SUCCESSFUL")
        print("-" * 45)

        print("Ticker:", ticker)
        print("Total rows:", len(df))
        print("First available date:", df["date"].min())
        print("Last available date:", df["date"].max())

        print("\nColumns:")
        print(df.columns.tolist())

        print("\nFirst 5 records:")
        print(df.head().to_string(index=False))

        print("\nLast 5 records:")
        print(df.tail().to_string(index=False))

        print("\nSaved file:", file_path)

        return df

    except Exception as e:
        print(f"DOWNLOAD ERROR: {ticker}: {e}")
        return None


if __name__ == "__main__":

    data = download_stock_data(
        ticker="RELIANCE",
        period="5y"
    )


