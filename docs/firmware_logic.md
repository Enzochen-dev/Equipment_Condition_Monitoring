# Firmware logic / 韌體原理

![Flow](figures/firmware_logic.png)

`setup()` initializes GPIO, DHTesp, I2C and Serial, wakes MPU via register 0x6B. `loop()` uses elapsed-time checks (`millis()`) for nominal 10 ms MPU reads, 2 s DHT updates and 1 s reports; operations are sequential and may block. MPU reads six bytes starting at 0x3B, converts signed 16-bit acceleration values using 16384 counts/g. These are separate from synthetic X. / 初始化後利用經過時間排程；並非硬即時或完全非阻塞。

Synthetic X = A sin(2πft), f=5 Hz. Each successful MPU read contributes one synthetic sample. RMS = sqrt(sum(x²)/N); positive-going zero crossings estimate average period and frequency. `micros()` timestamps successive successful samples for min/avg/max gap. Report effective rate = sample count / elapsed reporting interval. / 使用成功讀取作為合成取樣觸發，並非 MPU 真實振動；以跨越零點估計週期。

![Persistence](figures/alarm_persistence.png)

`classifyVibration` uses 0.25g and 0.40g. `updateVibrationStatus` requires three consecutive valid windows at the same higher level; equal/lower clears pending, lower applies immediately. Temperature <60 NORMAL; 60–70 WARNING; >70 ALARM. Final status uses higher known level; if both channels are valid and level normal, green; if normal level but missing data, all off / NO DATA. Known elevated state can remain despite missing data. Humidity is logged only. / 警報採較高等級，缺失時不可將正常等級直接當成已驗證正常。

Fault firmware reads the unused 0x69 address W6–9, invalidates stale MPU data, resets gap and crossing history on failure; W14–19 overwrites DHT reads with NaN; W25–29 adds one 80 ms delay in each window. `CSV` + `DIAG` preserve read counts and flags. `confirmed_vibration` can still be NORMAL during a missing-data window; it is a retained state, not a valid measurement. / 故障版額外檢查讀取錯誤與資料有效性；不是硬體修復。
