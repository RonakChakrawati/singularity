## Stock Universe Selection Methodology

### Sampling Technique
Stratified Random Sampling with proportional allocation.

### Population
NIFTY 500 companies.

### Sample Size
50 companies.

### Stratification Variable
Industry sector.

### Sampling Procedure
1. Obtain the NIFTY 500 company list and sector classifications.
2. Divide companies into sector-based groups.
3. Calculate the proportional allocation for each sector.
4. Randomly select companies from each sector.
5. Combine selections to create the final 50-stock universe.

### Allocation Formula

n_h = (N_h / N) × n

### Random Seed
42 (proposed; final seed to be approved by the team).

### Reproducibility
The same input constituent list, sector classifications, allocation procedure and random seed should reproduce the same stock selection.

### Bias Prevention
No manual replacements based on company popularity, historical returns or personal preferences are permitted.

### Data Reference
Record the source, constituent-list date and sector-classification date.