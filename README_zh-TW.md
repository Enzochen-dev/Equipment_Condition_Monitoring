# 虛擬設備狀態監測原型

**Enzo Chen｜ESP32 · Wokwi · Arduino C++ · Python**

以 Wokwi 模擬環境整合感測器讀取、合成振動 RMS 分析、警報持續性、結構化資料輸出、Python 趨勢分析及控制變因故障診斷。此為 AI 輔助開發之學習專案，不代表實體設備維修或工業安全驗證。

![實際電路](docs/screenshots/circuit_configuration.png)


## Wokwi 線上模擬展示

### 1. 設備狀態監測與警報驗證

[▶ 開啟正常監測展示](https://wokwi.com/projects/482189496518151169)

展示溫濕度與三軸加速度讀取、合成振動 RMS 分析、取樣效能統計，以及連續異常警報確認機制。

### 2. 故障注入與恢復驗證

[▶ 開啟故障測試展示](https://wokwi.com/projects/481382807661317121)

展示 I2C 通訊異常、感測器無效資料及程式阻塞延遲等三類故障，並觀察故障排除後的恢復情況。

以上均為 Wokwi 虛擬模擬，不涉及實際半導體設備維修。實驗統計成果以作品集保存的原始測試資料為依據。


## 快速重現
在解壓縮後的專案根目錄執行：

```powershell
py -3.12 -m pip install -r requirements.txt
py -3.12 scripts/extract_serial_data.py
py -3.12 scripts/analyze_monitoring.py
py -3.12 scripts/analyze_fault_recovery.py
py -3.12 scripts/verify_archived_results.py
```

macOS/Linux 可改用相容環境的 `python3`。兩套分析各自使用已保存的 23 與 37 筆資料，不串接時間線。重跑會覆寫產出，建議先複製一份專案。Wokwi 新建 ESP32 專案後，選擇 `firmware/monitoring/` 或 `firmware/fault_injection/`，完整複製同一資料夾的三個設定分頁。DHT 預設 39.2°C / 50.5%RH。監測收集 23 窗，故障收集 37 窗（34 窗完成，額外三窗恢復）。手動複製 Serial 文字，再執行擷取及分析。故障分析程式驗證固定 37 窗測試。

## 結果摘要
- 監測：平均 95.65 Hz、合成訊號頻率 4.94–5.02 Hz，10 個即時非正常窗、4 個確認非正常窗，8 筆事件。
- I2C：381/381 失敗，恢復後 376/376 成功；DHT：6 個無效窗，MPU 562/562 成功。
- 阻塞：93.6 → 85.8 → 93.6 Hz，下降 8.33%。

![阻塞比較](results/fault_recovery/blocking_comparison.png)

## 資料夾
`firmware` 原始碼、`scripts` 擷取與分析、`data` 原始與結構化紀錄、`results` 十張圖及統計、`docs` 雙語 PDF、操作說明、測試情境、診斷表、實際截圖與原理圖。

## 限制
合成 RMS 不代表真實機械振動。Serial 格式輸出自動化、檔案擷取為人工。缺失值保留 nan；確認振動狀態可能保留舊等級，須搭配有效性欄位判讀。門檻為示範設定，未驗證安全控制。阻塞測試並未識別既有取樣抖動根因。發布版保留原接線、電阻 1 kΩ，預設溫度改為 39.2°C，監測程式補明確 enum 宣告；未重新於 Wokwi 驗證發布包，無公開連結。數據來自先前實際模擬紀錄。

詳細請看 [操作指南](docs/operation_guide.md)、[測試情境](docs/test_scenarios.md)、[排查表](docs/troubleshooting.md)、[資料字典](data/data_dictionary.md)、[程式原理](docs/firmware_logic.md)。

[Release verification / 發布驗證](docs/verification.md)
