# Virtual Equipment Condition Monitoring Prototype

**Enzo Chen | ESP32 · Wokwi · Arduino C++ · Python**

A simulated monitoring prototype for sensor acquisition, synthetic vibration analysis, alarm persistence, structured logging, and controlled fault diagnosis. This is a learning project developed with AI assistance; it does not represent physical semiconductor equipment maintenance or an industrial safety system.

![Wokwi circuit](docs/screenshots/circuit_configuration.png)


## Live Wokwi Simulations

### 1. Monitoring & Alarm Verification

[▶ Run Monitoring Demo](https://wokwi.com/projects/482189496518151169)

Demonstrates sensor monitoring, synthetic vibration RMS analysis, sampling performance, and alarm persistence.

### 2. Fault Injection & Recovery

[▶ Run Fault Injection Demo](https://wokwi.com/projects/481382807661317121)

Demonstrates I2C communication failures, invalid sensor readings, controlled blocking delays, and recovery verification.

Both simulations use Wokwi virtual hardware. The reported experimental results are based on archived Wokwi test runs.


## Quick start (reproduce the supplied data and charts)

Python 3.12 recommended. From the project root:

```powershell
py -3.12 -m pip install -r requirements.txt
py -3.12 scripts/extract_serial_data.py
py -3.12 scripts/analyze_monitoring.py
py -3.12 scripts/analyze_fault_recovery.py
py -3.12 scripts/verify_archived_results.py
```

On macOS/Linux, use `python3` with a compatible Python environment. In Windows, use `py -3.12` rather than an unrelated MSYS2 interpreter. Existing CSVs are included; extraction recreates them from supplied raw logs. Output is written under `results/monitoring/` and `results/fault_recovery/` and may overwrite existing generated results. The fault analysis validates the exact 37-window experiment; collect 37 windows for a new comparable run. Keep the supplied evidence intact by working in a copy.

## Run the simulation

Create a Wokwi ESP32 project with the matching ESP32 DevKit C V4 board. Replace the three tabs `sketch.ino`, `diagram.json`, and `libraries.txt` with files from **one** of `firmware/monitoring/` or `firmware/fault_injection/`. Do not mix the two firmware sets. Install the listed DHT library if prompted. Start simulation, confirm the MPU is found, and leave DHT at 39.2 °C / 50.5% RH. Collect 23 reports for monitoring or 37 for fault injection (planned completion W34, three extra recovery reports). Copy Serial Monitor text into the corresponding `data/raw/` log in a working copy. Stop/pause after the intended report. Run the commands above again. No public Wokwi URL is supplied; the current publication configuration is not independently rerun in Wokwi.

## Results

| Experiment | Outcome |
|---|---|
| Monitoring (23 windows) | Mean 95.65 Hz; synthetic frequency 4.94–5.02 Hz; 10 instant vs 4 confirmed non-normal windows; 8 alarm events |
| I2C failure (W6–9) | 381/381 failed attempts; W10–13 376/376 successful reads |
| Invalid DHT data (W14–19) | Six invalid windows; 562/562 successful MPU reads; recovered W20 |
| 80 ms blocking (W25–29) | Mean rate 93.6 → 85.8 → 93.6 Hz before/during/after; 8.33% decrease |

![Blocking experiment](results/fault_recovery/blocking_comparison.png)

## Repository map

- `firmware/` — two standalone sketches, circuit JSON and library list.
- `scripts/` — extraction and analysis (Traditional Chinese comments).
- `data/raw/` — captured Serial Monitor text; `data/processed/` — CSV data, 23 × 24 and 37 × 28; `data/configuration/` — original circuit JSON (69.5 °C).
- `results/` — four monitoring and six fault-recovery plots, event tables and summaries.
- `docs/` — bilingual reports, one-page overviews, operation guide, test matrix, troubleshooting, diagrams and five actual screenshots.

## Scope and evidence

The 5 Hz sine signal is generated in software, sampled only after successful MPU reads; RMS is **not** derived from mechanical vibration. Serial output is automatically formatted but capture/export is manual. Temperature and RMS thresholds are demonstration settings. Missing values remain `nan`; zero successful reads are genuinely 0 Hz. `confirmed_vibration` can retain the last known level while validity is false; consult flags and final status. No startup retry, industrial interlocks, or automatic file storage are claimed. Blocking experiments show the injected delay effect, not the root cause of pre-existing jitter. Publication changes: original wiring retained, 1 kΩ resistors documented, default temperature changed to 39.2 °C, monitoring sketch adds explicit enum/function declarations; no monitoring algorithms changed. Numerical results refer to earlier actual Wokwi runs; the renamed package and adjusted configuration have not been rerun on Wokwi.

Read [operation guide](docs/operation_guide.md), [test scenarios](docs/test_scenarios.md), [troubleshooting](docs/troubleshooting.md), [data dictionary](data/data_dictionary.md) and [firmware logic](docs/firmware_logic.md).

[Release verification / 發布驗證](docs/verification.md)
