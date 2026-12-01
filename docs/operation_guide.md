# Operation guide / 操作指南

## Reproduce existing evidence / 重現既有成果
See root README for commands. Python 3.12, pandas, matplotlib. Run from project root; the scripts use their own absolute project-relative paths. No Wokwi or hardware is needed to regenerate plots from archived logs.

## Simulate / 模擬操作
1. Create ESP32 DevKit C V4 Wokwi project. Copy the three files from one firmware folder into the corresponding tabs. / 建立對應板型，複製同一模式的三個分頁。
2. Monitoring mode: `AUTO_TEST_SEQUENCE=true`; fault mode: `FAULT_TEST_MODE=true`. Keep temperature at 39.2°C and humidity at 50.5%. / 維持自動測試與正常溫度。
3. Start. `MPU6050 FOUND!` indicates startup communication. Serial is 115200 baud. First DHT reading arrives about 2 s after initialization; first report can be NO DATA. / 初次 DHT 尚未讀取屬正常。
4. Capture one complete run, W1–23 monitoring or W1–37 fault test. W34 completion marker; keep extra W35–37 for comparison. Copy the whole Serial text (CSV and DIAG). Avoid mixed runs and duplicate windows. / 擷取單次完整紀錄。
5. Save to matching raw log in a COPY of this repository; rerun extraction and analysis. For a separate capture, use `py -3.12 scripts/extract_serial_data.py --mode fault_injection --source capture.txt --output capture.csv`. Analysis of new captures requires matching the supplied schema and expected test window schedule.
6. Temperature demonstration: after normal vibration (W20+ monitoring), change DHT settings to 39.2, 61.1, 76.0°C, wait for next DHT read; green/yellow/red. Restore 39.2°C before the scheduled tests. / 手動溫度測試在振動正常時執行，避免干擾。

## Acceptance / 驗收
Verify 23 and 37 rows, distinct consecutive windows, 1 s report spacing for the archived data, 4 + 6 plots, 8 alarm events and 6 fault transitions. New runs may differ in timing and RMS decimals; do not treat exact historical metrics as hard requirements. Fault analysis checks 37 windows. No Wokwi link is provided; publication configuration should be rerun locally to verify.
