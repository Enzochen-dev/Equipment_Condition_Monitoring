# Test scenarios / 測試情境

| Scenario | Method | Expected / observed validation | Evidence |
|---|---|---|---|
| Communication / 通訊 | Startup and W2–3 | MPU found; DHT valid; readings available | Archived logs / 原始紀錄 |
| Temperature / 溫度 | 39.2 / 61.1 / 76.0°C | Green / yellow / red | Three screenshots / 三張截圖 |
| RMS & frequency | A=0.30 / 0.45 / 0.60g; 5 Hz | ~0.212 / 0.318 / 0.424g; near 5 Hz | Monitoring CSV |
| Transient alarm / 短暫異常 | W4–5; recovery W6 | No confirmed ALARM; pending clears | Monitoring CSV |
| Sustained alarm / 持續異常 | W9–12; recovery W13 | Confirm W11; clear W13 | Monitoring CSV |
| Sustained warning / 持續警告 | W16–19; recovery W20 | Confirm W18; clear W20 | Monitoring CSV |
| CSV logging / 紀錄 | W1–23; W1–37 | 1 row/window; valid flags; no duplicates | Raw & processed logs |
| I2C failure / 通訊失敗 | W6–9 wrong address; W10–13 recovery | 0 successful samples; 381 errors; 376 recovered reads | Fault CSV/DIAG |
| DHT failure / 無效值 | W14–19 NaN; W20 recovery | 6 invalid windows; MPU still valid; NO DATA | Fault CSV/DIAG |
| Blocking / 阻塞 | W20–24 / W25–29 / W30–34 | Rate falls then recovers; no I2C errors | Fault CSV/DIAG |

Temperature screenshots demonstrate visible outputs only, not full timestamped serial evidence. Exact threshold boundaries and mixed-severity faults are not exhaustively tested. / 溫度截圖為視覺佐證，未提供同步完整紀錄；未完整測試所有邊界與混合故障。
