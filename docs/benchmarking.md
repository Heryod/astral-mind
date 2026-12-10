# Astral-Mind Automated Benchmarking

We uses **Fastchess** on a dedicated **Azure VM** (`Standard_F4s_v2`, 4 vCPU) managed by GitHub Actions to measure engine strength changes under consistent, non-throttled hardware conditions.

---

## How the Automation Works

Every benchmark run follows a 3-stage pipeline defined in `.github/workflows/benchmark.yml`:

1. **Provision (`prepare-and-start-vm`)** ~ Runs on a standard GitHub runner. It validates permissions, parses the selected preset and branches, and powers on the Azure VM (`vm-astral-mind`).
2. **Benchmark (`run-fastchess`)** ~ Runs on our self-hosted Azure VM (`azure-chess`). It checks out both the **New** and **Base** revisions, compiles the `astral-mind` target in Release mode (`-O3 -march=native -DNDEBUG`), enables BMI2 on x86-64 via CMake, verifies UCI protocol compliance (`fastchess --compliance`), and plays a paired-opening match using `UHO_Lichess_4852_v1.epd` (each opening is played twice with reversed colors).
3. **Teardown (`stop-vm`)** ~ Runs automatically regardless of whether the match passed or failed, deallocating the Azure VM so compute billing stops immediately.

> **Queueing & Security:** A global concurrency lock (`azure-chess-vm-lock`) queues multiple requests so two benchmarks never compete for CPU on the same VM. For security, PRs from external forks cannot trigger the self-hosted runner.

---

## How to Run a Benchmark

### 1. Automatic (Pull Requests to `main`)
Opening or pushing new commits to any Pull Request targeting `main` (for example, `dev -> main`) automatically triggers the default **`stc`** benchmark and posts the results as a PR comment.

### 2. On-Demand via PR Comment (Recommended for Feature Branches)
For PRs targeting `dev` (or to re-run a PR to `main` with a different preset), any repository collaborator can post one of these commands as a PR comment:

| Command | Effect |
| :--- | :--- |
| `/test` | Runs the default **`stc`** test (PR branch vs. PR target branch) |
| `/test quick` | Runs a fast **`quick`** SPRT check for large changes |
| `/test ltc` | Runs a long time control **`ltc`** verification test |
| `/test fixed` | Runs a fixed 2,000-game match (1,000 pairs) to measure exact Elo |

When accepted, the bot adds an 👀 reaction to your comment and posts the results once finished.

### 3. Manual Run via GitHub Actions UI
To compare any two branches or commits without opening a Pull Request:
1. Go to **Actions → Astral-Mind Benchmark (Fastchess)**.
2. Click **Run workflow** (keep the branch selector on `main`).
3. Fill in `test_branch`, `base_branch`, `preset`, and `rounds`, then start the job.
4. View the output in the run's **Summary** tab.

---

## Benchmark Presets

All SPRT presets use `alpha=0.05`, `beta=0.05`, the normalized Elo (pentanomial) model, and a hard cap of **10,000 opening pairs (20,000 games)** ~ SPRT stops early as soon as statistical confidence is reached.

| Preset | Time Control | SPRT Bounds (`elo0` / `elo1`) | Max Games | Best Used For |
| :--- | :--- | :--- | :--- | :--- |
| **`quick`** | `4+0.04` | `0` / `10` | 20,000 | Early-stage features and big search/eval changes |
| **`stc`** | `8+0.08` | `0` / `5` | 20,000 | Standard PR verification (default) |
| **`ltc`** | `40+0.4` | `0` / `3` | 20,000 | Time management, LMR/pruning tweaks, and pre-release checks |
| **`fixed`** | `8+0.08` | Disabled | 2,000 (comment) / custom | Measuring exact Elo gain (e.g., end-of-sprint milestones) |

---

## Reading the Results

* **SPRT Result (`H1` / `H0`):**
  * **`H1 accepted` (PASS):** The change is statistically likely to be stronger than the baseline.
  * **`H0 accepted` (FAIL):** The change failed to meet the Elo gain threshold (regression or neutral).
* **nElo / Elo:** Estimated rating difference of `New` relative to `Base` with a 95% confidence interval (`±`).
* **Ptnml(0-2) (`[LL, LD, DD+WL, WD, WW]`):** Pentanomial score distribution across opening pairs (playing both sides of each position).