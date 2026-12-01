# Release verification / 發布版驗證

- Raw-to-CSV: both archived logs re-extracted; output CSVs byte-for-byte equal to the previously archived processed CSVs (23×24 and 37×28). / 重新擷取與原有 CSV 完全一致。
- Python: both analyses rerun with pandas 2.2.3 and matplotlib 3.10.8; four + six plots and all event/summary files regenerated. The archived verification script checks schema, consecutive windows, reporting intervals, persistence, fault detection and recovery, blocking statistics, event counts and plot inventory. / 兩套分析已重跑並通過封存數據驗證。
- Firmware: both release sketches compiled with a host C++ compiler and mock Arduino/DHT/Wire interfaces; 20 monitoring and 34 fault-test windows executed in the mock harness. This is a syntax/control-flow check only, not ESP32 compilation or new simulation evidence. / 本機模擬函式庫編譯及流程檢查，不等於 Wokwi 實際執行。
- Configuration: original diagram preserved; both release diagrams use the supplied wiring and 1 kΩ resistors, with initial DHT temperature changed to 39.2°C as approved. / 原始電路保留，正式配置調整初始溫度。
- PDF: both 10-page technical reports and both one-page summaries rendered and visually reviewed. / 四份 PDF 皆完成渲染檢查。
- Outstanding: published sketches and adjusted configuration have not been independently recompiled in Wokwi. No public project URL; no industrial hardware validation. New simulations may yield different timing results. / 尚未重新於 Wokwi 驗證發布版，無公開連結或實機驗證。

To verify the archived results after regenerating them:

```powershell
py -3.12 scripts/verify_archived_results.py
```
