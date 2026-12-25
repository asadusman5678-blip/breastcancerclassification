# Breast Cancer Classification using KNN (C++)

A C++ object-oriented program that classifies a breast tumour sample as **benign** or **malignant** using K-Nearest Neighbours (K = 3).

> **Educational project only.** It is not a medical or diagnostic tool.

## Features
- Classifies a sample from mean radius, mean texture and mean perimeter
- Shows the 3 nearest neighbours, their distances and the votes
- Flags a sample for review if the vote is split or the sample is unusually far
- Adds verified samples to a working copy of the data and keeps a history
- Runs three accuracy experiments
- Console menu and a simple localhost web page

## How it works
1. Features are min-max scaled using the reference data.
2. Euclidean distance is calculated to every reference sample.
3. The 3 closest samples vote.
4. A verified sample can then be added to the reference data.

## Build and run

**Dev-C++ (Windows):** open `Project1.dev`, add `-std=c++11` under *Tools > Compiler Options*, then *Compile & Run*.

**Command line (Windows, MinGW), from the project folder:**
```
g++ -std=c++11 src/*.cpp -o app -lws2_32
app
```

**Linux / macOS:**
```
g++ -std=c++11 src/*.cpp -o app
./app
```
Run the program from the project folder so it can find `data/`.

## Menu
| Option | Action |
| --- | --- |
| 1 | Classify a new sample |
| 2 | Classify a sample from the expansion pool |
| 3 | Verify a pending sample |
| 4 | Show reference data |
| 5 | Run experiments |
| 6 | Start web interface at http://localhost:8080 |
| 0 | Exit |

## Project structure
```
include/                    class declarations
src/                        class code, menu and web server
data/reference.csv          40 known samples
data/expansion_pool.csv     20 samples that can be verified and added
data/test.csv               20 samples for measuring accuracy
wdbc.data                   original dataset (569 records)
prepare_dataset_cpp11.cpp   one-time program that created the CSV files
```
`working.csv`, `pending.csv` and `history.csv` are created when the program runs.

## OOP concepts
Encapsulation, inheritance (`BreastCancerSample` from `Sample`), composition (`Dataset` holds samples), a friend function (`operator<<`) and file handling.

## Results (20 test samples)
| Reference data | Accuracy | Malignant found |
| --- | --- | --- |
| 40 samples | 70% | 4 of 10 |
| 40 + 5 random (average of 100 runs) | 69.65% | - |
| 40 + 5 uncertain | 70% | 5 of 10 |

Adding samples did not improve accuracy. The uncertain-sample method also produced one false alarm.

## Limitations
- Only 3 of the 30 available features are used
- Very small data subset and test set
- Only K = 3 was tried
- Verified labels are trusted as entered

## Dataset
Wolberg, W., Mangasarian, O., Street, N., & Street, W. *Breast Cancer Wisconsin (Diagnostic)*. UCI Machine Learning Repository. https://doi.org/10.24432/C5DW2B (licensed CC BY 4.0). The CSV files here are a balanced 80-record subset with three features.

## About
Built as a group project for Object Oriented Programming at NUST.
