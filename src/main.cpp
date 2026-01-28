#include <Arduino.h>
#include "config.h"
#include "Role.h"
#include "network.h"

// ===== KHAI BÁO 3 TANK =====
Tank waterTank("Water", 1000.0f, PIN_WATER_SENSOR);
Tank chemTank("Chem", 100.0f, PIN_CHEM_SENSOR);
Tank mixTank("Mix", 500.0f, PIN_MIX_SENSOR);

// ===== KHAI BÁO 6 RELAY =====
Relay valve1("V1", PIN_WATER_TO_GARDEN_VALVE);
Relay valve2("V2", PIN_MIX_TO_GARDEN_VALVE);
Relay valve3("V3", PIN_WATER_TO_MIX_VALVE);
Relay valve4("V4", PIN_MIX_TO_CHEM_VALVE);
Relay valve5("V5", PIN_CHEM_TO_PUMP_VALVE);
Relay valve6("V6", PIN_PUMP_TO_MIX_VALVE);

// ===== KHAI BÁO 1 PUMP =====
Pump pump("Pump", PIN_CIRCULATION_PUMP);

// ===== STATE MACHINE =====
enum Step
{
  IDLE,
  STEP1_FILL_MIX,     // Bơm nước vào Mix (đọc sensor đến mức mục tiêu)
  STEP2_INPUT_AMOUNT, // Nhập lượng nước cần pha hóa chất
  STEP3_FILL_CHEM,    // Bơm sang Chem (đo Mix giảm đúng lượng)
  STEP4_CIRCULATE,    // Bơm tuần hoàn khuấy
  STEP5_CHECK_DONE,   // Kiểm tra hoàn thành
  DONE
};

Step currentStep = IDLE;
unsigned long lastPublish = 0;

// ===== BIẾN ĐIỀU KHIỂN =====
float targetMixVolume = 0; // Mục tiêu mực nước Mix (L)
float chemWaterAmount = 0;
float mixVolumeBeforeChem = 0;

// ===== ĐỌC CẢM BIẾN THỰC TẾ =====
float readSensor(int pin)
{
  // Đọc giá trị ADC (0-4095 trên ESP32)
  int rawValue = analogRead(pin);

  // Chuyển đổi sang lít tùy theo tank
  // VD: 0-4095 → 0-1000L cho waterTank
  // Bạn cần hiệu chỉnh công thức theo cảm biến thực tế

  if (pin == PIN_WATER_SENSOR)
    return map(rawValue, 0, 4095, 0, 1000); // 0-1000L
  else if (pin == PIN_CHEM_SENSOR)
    return map(rawValue, 0, 4095, 0, 100); // 0-100L
  else if (pin == PIN_MIX_SENSOR)
    return map(rawValue, 0, 4095, 0, 1000); // 0-1000L
  return 0.0f;
}

Role rlTank2Mix(10);
Role rlMix2Che(11);
Role rlMixPull(2);
Role rlMixPush(3);
SensorAnalog ssMix(67);
SensorAnalog ssTank(68);

void setup() 1
{
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== PUMP CONTROLLER (SENSOR-BASED) ===\n");

  // Cấu hình ADC cho cảm biến
  analogReadResolution(12); // 12-bit ADC (0-4095)
  pinMode(PIN_WATER_SENSOR, INPUT);
  pinMode(PIN_CHEM_SENSOR, INPUT);
  pinMode(PIN_MIX_SENSOR, INPUT);

  networkInit();
  delay(500);

step1:
  rlTank2Mix.on(); // digitalWrite(pin, HIGH);
  rlMixPush.off(); // digitalWrite(pin, HIGH);
  rlMix2Che.off(); // digitalWrite(pin, HIGH);
  rlMixPull.off(); // digitalWrite(pin, HIGH);
  state = STEP2_INPUT_AMOUNT
      step2 : if (ssMix.getValue() > 10) state = step3
                                                     step3 : rlTank2Mix.of(); // digitalWrite(pin, HIGH);
  rlMixPush.off();                                                            // digitalWrite(pin, HIGH);
  rlMix2Che.on();                                                             // digitalWrite(pin, HIGH);
  rlMixPull.off();                                                            // digitalWrite(pin, HIGH);
  state = 4 step4 : rlTank2Mix.of();                                          // digitalWrite(pin, HIGH);
  rlMixPush.off();                                                            // digitalWrite(pin, HIGH);
  rlMix2Che.on();                                                             // digitalWrite(pin, HIGH);
  rlMixPull.off();                                                            // digitalWrite(pin, HIGH);

  Serial.println("Commands:");
  Serial.println("  START <volume> - Bắt đầu pha (VD: START 400)");
  Serial.println("  V1 - Tưới nước sạch");
  Serial.println("  V2 - Tưới dung dịch");
  Serial.println("  STOP - Dừng tưới\n");
}

void loop()
{
  networkMaintain();

  // ===== ĐỌC CẢM BIẾN VÀ CẬP NHẬT TANK =====
  // waterTank.set(readSensor(PIN_WATER_SENSOR));
  // chemTank.set(readSensor(PIN_CHEM_SENSOR));
  mixTank.set(readSensor(PIN_MIX_SENSOR));

  // ===== STATE MACHINE =====
  switch (currentStep)
  {
  case IDLE:
  {
    if (Serial.available())
    {
      String cmd = Serial.readStringUntil('\n');
      cmd.trim();

      if (cmd.startsWith("START"))
      {
        int spaceIndex = cmd.indexOf(' ');
        if (spaceIndex > 0)
        {
          targetMixVolume = cmd.substring(spaceIndex + 1).toFloat();
        }

        Serial.printf("\n>>> BƯỚC 1: Bơm nước vào Mix Tank (Mục tiêu: %.0fL)\n", targetMixVolume);
        valve3.on();
        currentStep = STEP1_FILL_MIX;
      }
      else if (cmd == "V1")
      {
        Serial.println("Tưới nước sạch");
        valve1.on();
      }
      else if (cmd == "V2")
      {
        Serial.println("Tưới dung dịch");
        valve2.on();
      }
      else if (cmd == "STOP")
      {
        valve1.off();
        valve2.off();
        Serial.println("Dừng tưới");
      }
    }
    break;
  }

  case STEP1_FILL_MIX:
  {
    Serial.printf("[STEP1] Mix: %.1fL / %.0fL (%.0f%%)\r",
                  mixTank.get(), targetMixVolume, mixTank.percent());

    if (mixTank.get() >= targetMixVolume)
    {
      valve3.off();
      Serial.printf("\n✓ Mix Tank đầy: %.0fL\n", mixTank.get());
      Serial.println("\n>>> BƯỚC 2: Nhập lượng hóa chất cần pha");
      Serial.println("VD: CHEM 50 (đổ 50L hóa chất vào thùng pha)\n");
      currentStep = STEP2_INPUT_AMOUNT;
    }
    break;
  }

  case STEP2_INPUT_AMOUNT:
  {
    if (Serial.available())
    {
      String cmd = Serial.readStringUntil('\n');
      cmd.trim();

      if (cmd.startsWith("CHEM"))
      {
        int spaceIndex = cmd.indexOf(' ');
        if (spaceIndex > 0)
        {
          chemWaterAmount = cmd.substring(spaceIndex + 1).toFloat();

          if (chemWaterAmount > mixTank.get())
          {
            Serial.println("❌ Không đủ hóa chất trong Mix Tank!");
            break;
          }

          mixVolumeBeforeChem = mixTank.get();
          Serial.printf("\n>>> BƯỚC 3: Đang đổ %.0fL hóa chất vào thùng pha\n", chemWaterAmount);
          Serial.printf("Mix trước: %.0fL → Mục tiêu: %.0fL\n",
                        mixVolumeBeforeChem, mixVolumeBeforeChem - chemWaterAmount);

          valve4.on();
          currentStep = STEP3_FILL_CHEM;
        }
      }
    }
    break;
  }

  case STEP3_FILL_CHEM:
  {
    float volumeRemoved = mixVolumeBeforeChem - mixTank.get();

    Serial.printf("[STEP3] Mix: %.1fL | Đã bơm: %.1fL / %.0fL\r",
                  mixTank.get(), volumeRemoved, chemWaterAmount);

    // Kiểm tra xem đã bơm đủ lượng cần không (so sánh với sensor)
    if (volumeRemoved >= chemWaterAmount)
    {
      valve4.off(); // Đóng van bơm
      Serial.printf("\n✓ Đã bơm xong: Mix=%.0fL | Chem=%.0fL\n",
                    mixTank.get(), chemTank.get());

      Serial.println("\n>>> BƯỚC 4: Khuấy trộn (5 giây để hòa tan bột)");
      valve5.on(); // Mở van tuần hoàn
      valve6.on();
      pump.on(); // Bơm tuần hoàn
      currentStep = STEP4_CIRCULATE;
    }
    break;
  }

  case STEP4_CIRCULATE:
  {
    static unsigned long circulateStart = millis();
    unsigned long elapsed = millis() - circulateStart;

    Serial.printf("[STEP4] Khuấy: %lus / 5s\r", elapsed / 1000);

    if (elapsed >= 5000)
    {
      pump.off();
      valve5.off();
      valve6.off();
      Serial.println("\n✓ Khuấy xong\n");

      currentStep = STEP5_CHECK_DONE;
      circulateStart = millis();
    }
    break;
  }

  case STEP5_CHECK_DONE:
  {
    Serial.println("\n========== KẾT QUẢ HOÀN THÀNH ==========");
    Serial.printf("✓ Mix Tank: %.0fL (%.0f%%)\n", mixTank.get(), mixTank.percent());
    Serial.printf("✓ Nước: %.0fL (%.0f%%)\n", waterTank.get(), waterTank.percent());
    Serial.printf("✓ Hóa chất: %.0fL (%.0f%%)\n", chemTank.get(), chemTank.percent());
    Serial.println("========================================\n");

    currentStep = DONE;
    break;
  }

  case DONE:
  {
    Serial.println("Sẵn sàng tưới! Nhập: V1 (nước) hoặc V2 (dung dịch)\n");
    currentStep = IDLE;
    break;
  }
  }

  // ===== MQTT PUBLISH =====
  if (millis() - lastPublish >= 5000)
  {
    lastPublish = millis();
    networkPublish(waterTank.percent(), chemTank.percent(), mixTank.percent());
  }

  delay(100);
}