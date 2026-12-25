# Stratified Proportional Sampling Methodology (NIFTY 500)

## 1. Overview
This document outlines the methodology used to draw a reproducible, sector-representative sample of $n = 50$ companies from the **NSE NIFTY 500** universe ($N = 500$) using **stratified proportional random sampling** and the **largest remainder method**.

* **Source Dataset:** `ind_nifty500list.csv`
* **Universe Size ($N$):** 500 companies
* **Target Sample Size ($n$):** 50 companies
* **Stratification Variable:** `Industry` (20 unique sectors)
* **Data Quality:** 5 columns (`Company Name`, `Industry`, `Symbol`, `Series`, `ISIN Code`), 0 missing values
* **Random Seed:** `SEED = 42` (ensures full reproducibility)
* **Output File:** `data/nifty50_sample.csv`

---

## 2. Sampling Algorithm

### Step 1: Data Loading & Validation
The CSV is loaded and column headers are stripped of leading or trailing whitespace (`df.columns.str.strip()`) to prevent lookup errors.

### Step 2: Exact Proportional Allocation
For each sector $i$ with universe count $N_i$, the exact proportional quota $q_i$ is calculated as:

$$q_i = \left(\frac{N_i}{N}\right) \times n$$

Where:
* $N_i$ is the number of companies in sector $i$
* $N = 500$ is the total number of companies in the universe
* $n = 50$ is the target sample size

### Step 3: Largest Remainder Method (Hamilton Method)
Because exact quotas $q_i$ are fractional, simple rounding may cause the sum of sector allocations to differ from $n = 50$. To guarantee the sample sums to **exactly 50**:

1. **Take the floor** of each exact quota to get the integer baseline allocation:
   $$a_i = \lfloor q_i \rfloor$$
2. **Compute the remainder** of seats left to assign:
   $$R = n - \sum_{i} a_i$$
3. **Compute the fractional part** for each sector:
   $$r_i = q_i - a_i$$
4. **Assign $+1$ company** to the top $R$ sectors with the largest fractional remainders $r_i$.

### Step 4: Stratified Random Sampling
Within each sector where final allocation $a_i > 0$, companies are randomly sampled without replacement using a fixed seed (`random_state=42`).

> **Implementation Note (pandas 3.x / Python 3.14):**
> Using `df.groupby('Industry').apply(...)` drops the grouping column (`Industry`) in newer pandas versions, causing a `KeyError: 'Industry'` downstream. The script instead uses a `pd.concat()` list comprehension over `df.groupby('Industry')`, which cleanly preserves all 5 columns and avoids deprecation warnings.

---

## 3. Allocation Summary & Edge Cases

Under the exact largest remainder method for $n = 50$:
* **Selected Total:** 50 companies across **18 sectors**
* **Top Represented Sectors:**
  * Financial Services: `10`
  * Capital Goods: `7`
  * Healthcare: `4`
  * Automobile and Auto Components: `4`
  * Fast Moving Consumer Goods: `3`
  * Chemicals: `3`
  * Information Technology: `3`
* **Excluded Sectors (Rounded to 0):**
  * **Media Entertainment & Publication** ($N_i = 4$, exact quota $q_i = 0.4$)
  * **Diversified** ($N_i = 1$, exact quota $q_i = 0.1$)

Because these two sectors have fractional quotas below the cutoff of the top remainders, they receive an allocation of `0` under strict proportional rounding.

---

## 4. How to Run
Ensure `pandas` is installed and the input CSV path matches your local environment, then run:

```bash
python sampling.py
```

The script prints the full comparison table (`Universe_Count`, `Exact_Alloc`, `Sample_Alloc`) to the console and saves the final sample to `data/nifty50_sample.csv`.
---

## Addendum (25 December 2026, documentation audit)

- The tracked rebuild input is `data/raw/companies.csv` (50 symbols, all `EQ`, verified 25 Dec 2026). This methodology describes how an earlier sample was drawn; `sampling.py` is not part of the current one-command rebuild.
- Path mismatches in the original note/script: the script reads a hard-coded local Windows path (`C:\Users\Sudarshan\Downloads\ind_nifty500list.csv`, not tracked) and writes `python/data_pipeline/data/nifty50_sample.csv`, while §1 above says `data/nifty50_sample.csv`. Neither output path is the tracked universe file. Treat the run instructions in §4 as historical (same machine only).
