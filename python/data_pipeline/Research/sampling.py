import pandas as pd
from pathlib import Path

# --- Configuration ---
SEED = 42
TARGET_SIZE = 50
INPUT_CSV = r"C:\Users\Sudarshan\Downloads\ind_nifty500list.csv"
OUTPUT_CSV = Path(__file__).resolve().parent.parent / "data" / "nifty50_sample.csv"

# 1. Load dataset and clean column names
df = pd.read_csv(INPUT_CSV)
df.columns = df.columns.str.strip()

print(f"Loaded {len(df)} companies across {df['Industry'].nunique()} sectors.")
print(f"Columns: {df.columns.tolist()}\n")

# 2. Exact proportional allocation per sector
sector_counts = df["Industry"].value_counts()
exact_alloc = (sector_counts / len(df)) * TARGET_SIZE

# 3. Largest remainder method so allocations sum to exactly TARGET_SIZE (50)
alloc = exact_alloc.astype(int)
remainder = TARGET_SIZE - alloc.sum()
top_remainders = (exact_alloc - alloc).sort_values(ascending=False).index[:remainder]
alloc.loc[top_remainders] += 1

# 4. Stratified random sample (pd.concat preserves the 'Industry' column in pandas 3.x)
sample = pd.concat(
    [
        group.sample(n=alloc[sector], random_state=SEED)
        for sector, group in df.groupby("Industry")
        if alloc[sector] > 0
    ]
).reset_index(drop=True)

# 5. Print summary and sector allocation table
summary = pd.DataFrame(
    {
        "Universe_Count": sector_counts,
        "Exact_Alloc": exact_alloc.round(2),
        "Sample_Alloc": alloc,
    }
)
print(f"Selected {len(sample)} companies across {sample['Industry'].nunique()} sectors.\n")
print(summary.to_string())

# 6. Save output CSV (creates the data/ folder if it doesn't exist)
OUTPUT_CSV.parent.mkdir(parents=True, exist_ok=True)
sample.to_csv(OUTPUT_CSV, index=False)
print(f"\nSaved sample to: {OUTPUT_CSV}")