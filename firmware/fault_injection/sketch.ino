#include "DHTesp.h"
#include <Wire.h>
#include <math.h>

// 振動等級型別必須先於 Arduino 自動產生的函式宣告
enum VibLevel {
  VIB_NORMAL = 0,
  VIB_WARNING = 1,
  VIB_ALARM = 2
};

// 明確宣告使用自訂型別的函式，避免 Arduino 自動宣告順序錯誤
const char* vibrationName(VibLevel level);
VibLevel classifyVibration(float rms);
bool updateVibrationStatus(VibLevel instantLevel);

// =====================================
// 1. 腳位設定
// =====================================
const int DHT_PIN = 15;
const int GREEN_LED = 18;
const int YELLOW_LED = 19;
const int RED_LED = 23;
const int MPU_ADDR = 0x68;

DHTesp dhtSensor;
bool mpuReady = false;

// 啟用故障注入；false 恢復振幅測試
const bool FAULT_TEST_MODE = true;
const unsigned long INJECTED_DELAY_MS = 80;
unsigned long mpuAttempts = 0;
unsigned long mpuReadErrors = 0;
unsigned long injectedDelayMs = 0;

// 依視窗決定故障種類，其他視窗皆為正常對照
const char* faultCase(unsigned long w) {
  if (!FAULT_TEST_MODE) return "ORIGINAL_TEST";
  if (w >= 6 && w <= 9) return "I2C_FAILURE";
  if (w >= 14 && w <= 19) return "DHT_FAILURE";
  if (w >= 25 && w <= 29) return "BLOCKING_DELAY";
  return "BASELINE_RECOVERY";
}

// =====================================
// 2. 取樣與報告間隔
// =====================================
const unsigned long MPU_INTERVAL = 10;
const unsigned long DHT_INTERVAL = 2000;
const unsigned long REPORT_INTERVAL = 1000;

unsigned long lastMpuTime = 0;
unsigned long lastDhtTime = 0;
unsigned long lastReportTime = 0;

// =====================================
// 3. MPU6050 加速度
// =====================================
float accelX = 0;
float accelY = 0;
float accelZ = 0;
bool accelValid = false;

// =====================================
// 4. 取樣統計
// =====================================
unsigned long sampleCount = 0;
unsigned long previousSampleUs = 0;
unsigned long minGapUs = 0;
unsigned long maxGapUs = 0;
unsigned long totalGapUs = 0;
unsigned long gapCount = 0;

// =====================================
// 5. Synthetic X 測試設定
// =====================================
const float TEST_FREQUENCY_HZ = 5.0f;

// true：自動進行 Persistence 驗證
// false：使用固定振幅
const bool AUTO_TEST_SEQUENCE = true;

const float FIXED_TEST_AMPLITUDE_G = 0.60f;

float currentTestAmplitudeG = 0.30f;
unsigned long completedWindows = 0;
unsigned long syntheticStartUs = 0;

float syntheticX = 0;
float syntheticMin = 0;
float syntheticMax = 0;
bool syntheticWindowHasData = false;

// =====================================
// 6. 頻率驗證
// =====================================
float previousSyntheticX = 0;
bool hasPreviousSynthetic = false;

unsigned long lastRiseUs = 0;
bool hasLastRise = false;
unsigned long periodSumUs = 0;
unsigned long periodCount = 0;

// =====================================
// 7. RMS 計算
// =====================================
float syntheticSquareSum = 0;
unsigned long syntheticRmsCount = 0;

// =====================================
// 8. 振動門檻
// =====================================
const float VIB_WARNING_THRESHOLD = 0.25f;
const float VIB_ALARM_THRESHOLD = 0.40f;

// =====================================
// 9. 新增：Persistence 設定
// =====================================
const unsigned int REQUIRED_WINDOWS = 3;

VibLevel confirmedVibration = VIB_NORMAL;
VibLevel pendingVibration = VIB_NORMAL;

unsigned int pendingWindows = 0;

VibLevel temperatureLevel = VIB_NORMAL;
bool dhtDataValid = false;
bool vibrationDataValid = false;

// 保存最近一次 DHT22 讀取結果，供每秒 CSV 紀錄使用
float latestTemperatureC = NAN;
float latestHumidityPct = NAN;

// =====================================
// 10. 測試情境：依分析視窗設定振幅
// =====================================
float amplitudeForWindow(
  unsigned long windowNumber
) {
  if (FAULT_TEST_MODE) return 0.30f;
  if (windowNumber <= 3) {
    return 0.30f;
  }
  if (windowNumber <= 5) {
    return 0.60f;
  }
  if (windowNumber <= 8) {
    return 0.30f;
  }
  if (windowNumber <= 12) {
    return 0.60f;
  }
  if (windowNumber <= 15) {
    return 0.30f;
  }
  if (windowNumber <= 19) {
    return 0.45f;
  }
  return 0.30f;
}

// =====================================
// 11. 狀態名稱
// =====================================
const char* vibrationName(VibLevel level) {
  switch (level) {
    case VIB_NORMAL:
      return "NORMAL";
    case VIB_WARNING:
      return "WARNING";
    case VIB_ALARM:
      return "ALARM";
  }
  return "UNKNOWN";
}

// =====================================
// 12. RMS 即時分類
// =====================================
VibLevel classifyVibration(float rms) {
  if (rms < VIB_WARNING_THRESHOLD) {
    return VIB_NORMAL;
  }
  if (rms < VIB_ALARM_THRESHOLD) {
    return VIB_WARNING;
  }
  return VIB_ALARM;
}

// =====================================
// 13. 新增：Persistence 判斷
// 回傳 true 代表剛完成升級確認
// =====================================
bool updateVibrationStatus(
  VibLevel instantLevel
) {
  // 當前狀態高於已確認狀態：
  // 必須連續 3 個分析視窗才升級
  if (instantLevel > confirmedVibration) {

    if (pendingWindows > 0 &&
        pendingVibration == instantLevel) {
      pendingWindows++;
    } else {
      pendingVibration = instantLevel;
      pendingWindows = 1;
    }

    if (pendingWindows >= REQUIRED_WINDOWS) {
      confirmedVibration = instantLevel;

      pendingWindows = 0;
      pendingVibration = VIB_NORMAL;

      return true;
    }

  } else {
    // 等級降低：立即更新
    // 等級相同：維持原狀
    if (instantLevel < confirmedVibration) {
      confirmedVibration = instantLevel;
    }

    // 取消任何尚未完成的升級計數
    pendingWindows = 0;
    pendingVibration = VIB_NORMAL;
  }

  return false;
}

// =====================================
// 14. 設備 LED 整合控制
// =====================================
const char* updateEquipmentLEDs() {
  VibLevel finalLevel =
    temperatureLevel > confirmedVibration
      ? temperatureLevel : confirmedVibration;

  bool normalVerified =
    dhtDataValid && vibrationDataValid;

  digitalWrite(GREEN_LED,
    finalLevel == VIB_NORMAL && normalVerified ? HIGH : LOW);

  digitalWrite(YELLOW_LED,
    finalLevel == VIB_WARNING ? HIGH : LOW);

  digitalWrite(RED_LED,
    finalLevel == VIB_ALARM ? HIGH : LOW);

  if (finalLevel == VIB_NORMAL && !normalVerified) {
    return "NO DATA";
  }

  return vibrationName(finalLevel);
}

// =====================================
// 15. CSV 資料紀錄
// =====================================
void printCsvHeader() {
  Serial.println("CSV_HEADER,window,uptime_ms,temperature_c,humidity_pct,dht_valid,temperature_status,mpu_x_g,mpu_y_g,mpu_z_g,mpu_window_valid,samples,effective_rate_hz,avg_interval_ms,min_interval_ms,max_interval_ms,test_amplitude_g,synthetic_rms_g,estimated_frequency_hz,vibration_valid,instant_vibration,confirmed_vibration,pending_windows,just_confirmed,final_led_status");
}

void printCsvRow(
  unsigned long windowNumber,
  unsigned long uptimeMs,
  float actualRate,
  float syntheticRms,
  float measuredHz,
  const char* instantName,
  bool justConfirmed,
  const char* finalLedStatus
) {
  // 本視窗沒有成功讀取 MPU6050 時，不輸出舊的加速度值
  bool mpuWindowValid = accelValid && sampleCount > 0 && mpuReadErrors == 0;

  // 沒有有效資料的數值欄位使用 nan，不用 0 代替缺值
  float avgGapMs = gapCount > 0
    ? totalGapUs / (gapCount * 1000.0f) : NAN;
  float minGapMs = gapCount > 0 ? minGapUs / 1000.0f : NAN;
  float maxGapMs = gapCount > 0 ? maxGapUs / 1000.0f : NAN;

  // 每個分析視窗輸出一筆，保留原本的英文監測報告
  // CSV 前綴用來辨識資料列，匯出時需移除
  Serial.printf(
    "CSV,%lu,%lu,%.2f,%.1f,%d,%s,%.3f,%.3f,%.3f,%d,%lu,%.1f,%.2f,%.2f,%.2f,%.2f,%.3f,%.2f,%d,%s,%s,%u,%d,%s\n",
    windowNumber, uptimeMs,
    latestTemperatureC, latestHumidityPct,
    dhtDataValid ? 1 : 0,
    dhtDataValid ? vibrationName(temperatureLevel) : "NO_VALID_DATA",
    mpuWindowValid ? accelX : NAN,
    mpuWindowValid ? accelY : NAN,
    mpuWindowValid ? accelZ : NAN,
    mpuWindowValid ? 1 : 0,
    sampleCount, actualRate, avgGapMs, minGapMs, maxGapMs,
    currentTestAmplitudeG, syntheticRms, measuredHz,
    vibrationDataValid ? 1 : 0,
    instantName, vibrationName(confirmedVibration),
    pendingWindows, justConfirmed ? 1 : 0, finalLedStatus
  );
}

// =====================================
// SETUP
// =====================================
void setup() {
  Serial.begin(115200);
  printCsvHeader();
  Serial.println("DIAG_HEADER,window,fault_case,mpu_attempts,mpu_read_errors,dht_valid,injected_delay_ms");
  Serial.println(FAULT_TEST_MODE ? "FAULT TEST MODE: ON" : "FAULT TEST MODE: OFF");

  dhtSensor.setup(DHT_PIN, DHTesp::DHT22);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  Wire.begin(21, 22);

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00);

  mpuReady = (Wire.endTransmission() == 0);

  if (mpuReady) {
    Serial.println("MPU6050 FOUND!");
  } else {
    Serial.println("MPU6050 NOT FOUND!");
  }

  unsigned long now = millis();

  lastMpuTime = now;
  lastDhtTime = now;
  lastReportTime = now;

  syntheticStartUs = micros();

  if (AUTO_TEST_SEQUENCE || FAULT_TEST_MODE) {
    currentTestAmplitudeG = amplitudeForWindow(1);
    Serial.println("AUTO TEST SEQUENCE: ON");
  } else {
    currentTestAmplitudeG =
      FIXED_TEST_AMPLITUDE_G;
    Serial.println("AUTO TEST SEQUENCE: OFF");
  }
}

// =====================================
// LOOP
// =====================================
void loop() {
  unsigned long now = millis();
  unsigned long activeWindow = completedWindows + 1;

  // Case 03：在視窗中段阻塞一次，並更新時間，避免使用過期時間
  if (FAULT_TEST_MODE && activeWindow >= 25 && activeWindow <= 29 &&
      injectedDelayMs == 0 && now - lastReportTime >= 500) {
    delay(INJECTED_DELAY_MS);
    injectedDelayMs = INJECTED_DELAY_MS;
    now = millis();
  }

  // =====================================
  // A. MPU6050 每 10 ms 讀取
  // =====================================
  if (mpuReady &&
      now - lastMpuTime >= MPU_INTERVAL) {

    lastMpuTime = now;

    // Case 01：使用未配置的位址，實際執行 I2C 通訊並檢查回傳值
    uint8_t readAddress = (FAULT_TEST_MODE && activeWindow >= 6 &&
                           activeWindow <= 9) ? 0x69 : MPU_ADDR;
    mpuAttempts++;
    bool readOK = false;
    Wire.beginTransmission(readAddress);
    Wire.write(0x3B);

    if (Wire.endTransmission(false) == 0) {

      uint8_t bytes = Wire.requestFrom(
        readAddress,
        (uint8_t)6
      );

      if (bytes == 6) {
        int16_t ax =
          (Wire.read() << 8) | Wire.read();
        int16_t ay =
          (Wire.read() << 8) | Wire.read();
        int16_t az =
          (Wire.read() << 8) | Wire.read();

        accelX = ax / 16384.0f;
        accelY = ay / 16384.0f;
        accelZ = az / 16384.0f;

        readOK = true;
        accelValid = true;
        sampleCount++;

        unsigned long currentSampleUs = micros();

        // A1. 取樣間隔統計
        if (previousSampleUs != 0) {
          unsigned long gapUs =
            currentSampleUs - previousSampleUs;

          if (gapCount == 0 || gapUs < minGapUs) {
            minGapUs = gapUs;
          }
          if (gapUs > maxGapUs) {
            maxGapUs = gapUs;
          }

          totalGapUs += gapUs;
          gapCount++;
        }
        previousSampleUs = currentSampleUs;

        // A2. Synthetic X 正弦波
        float timeSeconds =
          (currentSampleUs - syntheticStartUs)
          / 1000000.0f;

        syntheticX =
          currentTestAmplitudeG *
          sinf(
            2.0f * PI *
            TEST_FREQUENCY_HZ *
            timeSeconds
          );

        // A3. Min / Max
        if (!syntheticWindowHasData) {
          syntheticMin = syntheticX;
          syntheticMax = syntheticX;
          syntheticWindowHasData = true;
        } else {
          if (syntheticX < syntheticMin) {
            syntheticMin = syntheticX;
          }
          if (syntheticX > syntheticMax) {
            syntheticMax = syntheticX;
          }
        }

        // A4. RMS 累積
        syntheticSquareSum +=
          syntheticX * syntheticX;

        syntheticRmsCount++;

        // A5. 頻率驗證
        if (hasPreviousSynthetic &&
            previousSyntheticX <= 0.0f &&
            syntheticX > 0.0f) {

          if (hasLastRise) {
            unsigned long periodUs =
              currentSampleUs - lastRiseUs;

            if (periodUs > 0) {
              periodSumUs += periodUs;
              periodCount++;
            }
          }

          lastRiseUs = currentSampleUs;
          hasLastRise = true;
        }

        previousSyntheticX = syntheticX;
        hasPreviousSynthetic = true;
      }
    }
    // 避免沿用舊讀值，也不把中斷期間算入恢復後的取樣間隔或週期
    if (!readOK) {
      mpuReadErrors++;
      accelValid = false;
      vibrationDataValid = false;
      previousSampleUs = 0;
      hasPreviousSynthetic = false;
      hasLastRise = false;
      pendingWindows = 0;
      pendingVibration = VIB_NORMAL;
      updateEquipmentLEDs();
    }
  }

  // =====================================
  // B. DHT22 每 2 秒讀取
  // =====================================
  if (now - lastDhtTime >= DHT_INTERVAL) {
    lastDhtTime = now;

    unsigned long dhtStartUs = micros();

    TempAndHumidity data =
      dhtSensor.getTempAndHumidity();

    unsigned long dhtDurationUs =
      micros() - dhtStartUs;

    // Case 02：刻意覆蓋讀值，模擬感測器回傳無效資料
    // 這是軟體注入，不代表 DHT22 實際通訊中斷
    if (FAULT_TEST_MODE && activeWindow >= 14 && activeWindow <= 19) {
      data.temperature = NAN;
      data.humidity = NAN;
    }

    Serial.print("Temperature: ");
    Serial.print(data.temperature, 2);
    Serial.println(" C");

    Serial.print("Humidity: ");
    Serial.print(data.humidity, 1);
    Serial.println(" %");

    Serial.print("DHT Read Time: ");
    Serial.print(dhtDurationUs / 1000.0, 2);
    Serial.println(" ms");

    // 更新溫度狀態，由整合函式統一控制 LED


    dhtDataValid =
      !isnan(data.temperature) &&
      !isnan(data.humidity);

    // 保存最新讀值；若讀取失敗，CSV 紀錄為缺值
    latestTemperatureC = dhtDataValid ? data.temperature : NAN;
    latestHumidityPct = dhtDataValid ? data.humidity : NAN;

    if (!dhtDataValid) {
      Serial.println("Status: SENSOR ERROR");

    } else if (data.temperature < 60.0f) {
      temperatureLevel = VIB_NORMAL;
      Serial.println("Status: NORMAL");

    } else if (data.temperature <= 70.0f) {
      temperatureLevel = VIB_WARNING;
      Serial.println("Status: WARNING");

    } else {
      temperatureLevel = VIB_ALARM;
      Serial.println("Status: ALARM - HIGH TEMPERATURE");
    }

    updateEquipmentLEDs();
  }

  // =====================================
  // C. 每秒產生一次監測報告
  // =====================================
  if (now - lastReportTime >= REPORT_INTERVAL) {
    unsigned long elapsed =
      now - lastReportTime;

    float actualRate =
      sampleCount * 1000.0f / elapsed;

    unsigned long currentWindow =
      completedWindows + 1;

    Serial.println(
      "====== EQUIPMENT MONITOR ======"
    );

    Serial.print("Test Window: ");
    Serial.println(currentWindow);

    Serial.print("Test Amplitude: ");
    Serial.print(currentTestAmplitudeG, 2);
    Serial.println(" g");

    // C1. MPU6050
    Serial.print("Fault Case: ");
    Serial.println(faultCase(currentWindow));
    Serial.print("MPU Read Attempts: ");
    Serial.println(mpuAttempts);
    Serial.print("MPU Read Errors: ");
    Serial.println(mpuReadErrors);
    Serial.print("DHT Valid: ");
    Serial.println(dhtDataValid ? 1 : 0);
    Serial.print("Injected Delay: ");
    Serial.print(injectedDelayMs);
    Serial.println(" ms");

    if (accelValid && sampleCount > 0 && mpuReadErrors == 0) {
      Serial.print("MPU X: ");
      Serial.print(accelX, 2);
      Serial.print(" g | Y: ");
      Serial.print(accelY, 2);
      Serial.print(" g | Z: ");
      Serial.print(accelZ, 2);
      Serial.println(" g");
    } else {
      Serial.println("MPU: NO VALID DATA");
    }

    // C2. 取樣統計
    Serial.print("Samples: ");
    Serial.println(sampleCount);

    Serial.print("Effective Rate: ");
    Serial.print(actualRate, 1);
    Serial.println(" Hz");

    if (gapCount > 0) {
      Serial.print("Avg Interval: ");
      Serial.print(
        totalGapUs / (gapCount * 1000.0), 2
      );
      Serial.println(" ms");

      Serial.print("Min Interval: ");
      Serial.print(minGapUs / 1000.0, 2);
      Serial.println(" ms");

      Serial.print("Max Interval: ");
      Serial.print(maxGapUs / 1000.0, 2);
      Serial.println(" ms");
    }

    // C3. Synthetic X
    Serial.println("--- SYNTHETIC X TEST ---");

    if (syntheticWindowHasData && mpuReadErrors == 0) {
      Serial.print("Synthetic Min: ");
      Serial.print(syntheticMin, 2);
      Serial.println(" g");

      Serial.print("Synthetic Max: ");
      Serial.print(syntheticMax, 2);
      Serial.println(" g");
    }

    // C4. RMS + Persistence
    // 先宣告本視窗的 CSV 欄位，沒有有效資料時維持缺值
    float syntheticRms = NAN;
    const char* instantName = "NO_DATA";
    bool justConfirmed = false;

    // 有任何通訊失敗的視窗不作振動分類，避免部分資料被視為正常
    if (syntheticRmsCount > 0 && mpuReadErrors == 0) {

      vibrationDataValid = true;
      syntheticRms = sqrtf(
        syntheticSquareSum / syntheticRmsCount
      );

      Serial.print("Synthetic RMS: ");
      Serial.print(syntheticRms, 3);
      Serial.println(" g");

      // 先取得本秒的即時等級
      VibLevel instantLevel =
        classifyVibration(syntheticRms);

      // 再更新 Persistence 確認狀態
      instantName = vibrationName(instantLevel);
      justConfirmed = updateVibrationStatus(instantLevel);

      Serial.print("Instant Vibration: ");
      Serial.println(vibrationName(instantLevel));

      Serial.print("Vibration Status: ");
      Serial.println(
        vibrationName(confirmedVibration)
      );

      if (justConfirmed) {
        Serial.println(
          "Persistence: CONFIRMED after 3 windows"
        );

      } else if (pendingWindows > 0) {
        Serial.print("Persistence: ");
        Serial.print(pendingWindows);
        Serial.print("/");
        Serial.print(REQUIRED_WINDOWS);
        Serial.print(" -> ");
        Serial.println(
          vibrationName(pendingVibration)
        );

      } else {
        Serial.println("Persistence: CLEAR");
      }

    } else {
      Serial.println("Synthetic RMS: NO DATA");
      Serial.println("Vibration Status: NO DATA");

      // 無有效資料時，中止持續性確認
      // 保留上一次已確認的振動警報等級
      vibrationDataValid = false;
      pendingVibration = VIB_NORMAL;
      pendingWindows = 0;
    }

    Serial.print("Final LED Status: ");
    const char* finalLedStatus = updateEquipmentLEDs();
    Serial.println(finalLedStatus);

    // C5. 頻率驗證
    float measuredHz = NAN;
    if (periodCount > 0 && vibrationDataValid) {

      float periodMs =
        periodSumUs / (periodCount * 1000.0f);

      measuredHz = 1000.0f / periodMs;

      Serial.print("Measured Period: ");
      Serial.print(periodMs, 2);
      Serial.println(" ms");

      Serial.print("Estimated Frequency: ");
      Serial.print(measuredHz, 2);
      Serial.println(" Hz");

    } else {
      Serial.println(
        "Frequency: collecting data"
      );
    }

    Serial.println(
      "==============================="
    );

    // C6. CSV 紀錄：必須在統計歸零及振幅切換前輸出
    printCsvRow(currentWindow, now, actualRate,
                syntheticRms, measuredHz, instantName,
                justConfirmed, finalLedStatus);
    Serial.printf("DIAG,%lu,%s,%lu,%lu,%d,%lu\n",
                  currentWindow, faultCase(currentWindow),
                  mpuAttempts, mpuReadErrors, dhtDataValid ? 1 : 0,
                  injectedDelayMs);
    if (FAULT_TEST_MODE && currentWindow == 34) {
      Serial.println("FAULT TEST COMPLETE - WINDOW 34");
    }

    // =====================================
    // D. 每秒統計歸零
    // =====================================
    sampleCount = 0;
    mpuAttempts = 0;
    mpuReadErrors = 0;
    injectedDelayMs = 0;

    minGapUs = 0;
    maxGapUs = 0;
    totalGapUs = 0;
    gapCount = 0;

    syntheticWindowHasData = false;

    syntheticSquareSum = 0;
    syntheticRmsCount = 0;

    periodSumUs = 0;
    periodCount = 0;

    lastReportTime = now;

    // =====================================
    // E. 切換下一個測試視窗的振幅
    // =====================================
    completedWindows++;

    if (AUTO_TEST_SEQUENCE || FAULT_TEST_MODE) {
      currentTestAmplitudeG =
        amplitudeForWindow(completedWindows + 1);
    } else {
      currentTestAmplitudeG =
        FIXED_TEST_AMPLITUDE_G;
    }
  }
}
