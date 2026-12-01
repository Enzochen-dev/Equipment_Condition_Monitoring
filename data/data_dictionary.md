# Data dictionary / 資料字典

24 monitoring fields; fault data adds the final four fields. `nan` means missing, not zero. Both experiments have independent time origins. DIAG repeats DHT validity, which is checked rather than duplicated. / 缺失保留 nan，兩次實驗時間軸獨立。

| Field | Unit/type | Meaning |
|---|---|---|
| `window` | index | Report window / 報告視窗 |
| `uptime_ms` | ms | Uptime at report / 開機累計時間 |
| `temperature_c` | °C | Latest valid temperature / 最近有效溫度 |
| `humidity_pct` | %RH | Latest valid humidity / 最近有效濕度 |
| `dht_valid` | 0/1 | DHT data validity / DHT 有效旗標 |
| `temperature_status` | enum | Temperature severity or NO_VALID_DATA / 溫度狀態 |
| `mpu_x_g` | g | Last X acceleration / X 軸加速度 |
| `mpu_y_g` | g | Last Y acceleration / Y 軸加速度 |
| `mpu_z_g` | g | Last Z acceleration / Z 軸加速度 |
| `mpu_window_valid` | 0/1 | MPU window validity / MPU 有效旗標 |
| `samples` | count | Successful samples / 成功取樣次數 |
| `effective_rate_hz` | Hz | Effective sample rate / 有效取樣頻率 |
| `avg_interval_ms` | ms | Mean successful-sample gap / 平均間隔 |
| `min_interval_ms` | ms | Minimum gap / 最小間隔 |
| `max_interval_ms` | ms | Maximum gap / 最大間隔 |
| `test_amplitude_g` | g | Synthetic sine amplitude / 合成振幅 |
| `synthetic_rms_g` | g | Synthetic RMS / 合成均方根 |
| `estimated_frequency_hz` | Hz | Estimated synthetic frequency / 合成頻率估計 |
| `vibration_valid` | 0/1 | Vibration analysis validity / 振動分析有效旗標 |
| `instant_vibration` | enum | Instant severity or NO_DATA / 即時狀態 |
| `confirmed_vibration` | enum | Retained confirmed severity / 確認狀態（可能保留） |
| `pending_windows` | count | Pending escalation windows / 待確認窗數 |
| `just_confirmed` | 0/1 | Escalation confirmed at this report / 本窗正式確認 |
| `final_led_status` | enum | Final LED status incl. NO DATA / 最終燈號 |
| `fault_case` | enum | Fault scenario tag / 故障情境 |
| `mpu_attempts` | count | MPU read attempts / 嘗試次數 |
| `mpu_read_errors` | count | MPU read errors / 失敗次數 |
| `injected_delay_ms` | ms | Injected blocking delay / 注入阻塞 |

Severity: NORMAL, WARNING, ALARM. Fault tags: BASELINE_RECOVERY, I2C_FAILURE, DHT_FAILURE, BLOCKING_DELAY. Startup W1 DHT invalid is expected. The raw logs supplied lack CSV_HEADER; extraction takes the schema from the sketch. / 原始記錄無完整表頭，依韌體欄位定義擷取。
