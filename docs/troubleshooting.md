# Troubleshooting / 故障排查

| Case | Symptom / 現象 | Injected cause / 注入原因 | Diagnostic / 依據 | Recovery / 排除 | Observed / 結果 |
|---|---|---|---|---|---|
| I2C | No valid MPU data | Address 0x69 instead of 0x68 | 381/381 errors, 0 Hz, RMS nan | Restore 0x68 | W10–13: 376/376 successes |
| DHT | Invalid temperature/RH | Software NaN override | 6 invalid windows; MPU 562/562 reads | Stop override | DHT valid W20; NORMAL |
| Blocking | Lower effective rate | 80 ms delay per window | 93.6 → 85.8 Hz; no I2C errors | Remove injected delay | 93.6 Hz; baseline restored |

All three planned cases met the scoped acceptance conditions. Timing jitter existed before the experiment (baseline window maximum up to 89.28 ms in W20–24). The root cause of baseline jitter is not isolated. Proposed further work (not implemented): profile Serial and I2C/DHT separately, separate timing-critical acquisition from reporting, add explicit sensor timeout/retry and independent sampling-performance alarms, validate real hardware. / 三種受控情境通過，未查明既有抖動根因；未實作的改善不列為成果。
