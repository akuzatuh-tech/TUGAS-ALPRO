const int PIN_TMP36 = A0;
const int PIN_BUTTON = 2;
const int PIN_LED_HIJAU = 6;
const int PIN_LED_BIRU = 7;
const int PIN_LED_MERAH = 8;
const int PIN_BUZZER = 9;

const int MAX_SAMPEL = 6;
const int MAX_LOG = 10;
const unsigned long SAMPLE_INTERVAL = 5000;
const unsigned long DEBOUNCE_DELAY = 200;

class CircularSuhuQueue {
private:
  float data[MAX_SAMPEL];
  int head;
  int tail;
  int count;
  float sum;

public:
  CircularSuhuQueue() : head(0), tail(0), count(0), sum(0.0f) {
    for (int i = 0; i < MAX_SAMPEL; i++) data[i] = 0.0f;
  }

  void enqueue(float nilai) {
    if (count == MAX_SAMPEL) {
      sum -= data[head];
      head = (head + 1) % MAX_SAMPEL;
      count--;
    }
    data[tail] = nilai;
    tail = (tail + 1) % MAX_SAMPEL;
    count++;
    sum += nilai;
  }

  float getAverage() const {
    if (count == 0) return 0.0f;
    return sum / (float)count;
  }

  int getCount() const {
    return count;
  }

  bool isFull() const {
    return count == MAX_SAMPEL;
  }

  void clear() {
    head = 0;
    tail = 0;
    count = 0;
    sum = 0.0f;
  }
};

class LogStack {
private:
  struct LogEntry {
    int statusKode;
    float rataSuhu;
    unsigned long waktuMs;
  };

  LogEntry entries[MAX_LOG];
  int top;

public:
  LogStack() : top(-1) {}

  bool isEmpty() const {
    return top < 0;
  }

  bool isFull() const {
    return top >= MAX_LOG - 1;
  }

  void push(int kode, float rataSuhu, unsigned long waktuMs) {
    if (isFull()) {
      for (int i = 0; i < top; i++) {
        entries[i] = entries[i + 1];
      }
      top--;
    }
    top++;
    entries[top].statusKode = kode;
    entries[top].rataSuhu = rataSuhu;
    entries[top].waktuMs = waktuMs;
  }

  bool popTop(int &outKode, float &outRata, unsigned long &outWaktu) {
    if (isEmpty()) return false;
    outKode = entries[top].statusKode;
    outRata = entries[top].rataSuhu;
    outWaktu = entries[top].waktuMs;
    top--;
    return true;
  }

  int size() const {
    return top + 1;
  }

  void clear() {
    top = -1;
  }

  int getKodeAt(int index) const {
    return entries[index].statusKode;
  }

  float getRataAt(int index) const {
    return entries[index].rataSuhu;
  }

  unsigned long getWaktuAt(int index) const {
    return entries[index].waktuMs;
  }
};

CircularSuhuQueue suhuQueue;
LogStack logStack;

bool sensorAktif = true;
bool lastReadingBtn = HIGH;
bool stableBtnState = HIGH;
unsigned long lastDebounceTime = 0;
unsigned long lastSampleTime = 0;

float bacaSuhuCelsius() {
  int adcVal = analogRead(PIN_TMP36);
  float voltage = adcVal * (5.0f / 1023.0f);
  return (voltage - 0.5f) * 100.0f;
}

int tentukanStatus(float avgSuhu) {
  if (avgSuhu < 20.0f) return 0;
  if (avgSuhu > 30.0f) return 2;
  return 1;
}

const char* namaStatus(int kode) {
  if (kode == 0) return "TERLALU DINGIN (<20C)";
  if (kode == 1) return "AMAN (20-30C)";
  if (kode == 2) return "PANAS / BAHAYA (>30C)";
  if (kode == 99) return "SENSOR ON";
  return "SENSOR OFF";
}

const char* aksiAC(int kode, bool aktif) {
  if (!aktif) return "STANDBY (Sensor OFF)";
  if (kode == 0) return "MENYALA - Mode Hemat / Naikkan Suhu Target";
  if (kode == 1) return "MENYALA - Mode Normal";
  return "MENYALA - Pendinginan Maksimal";
}

void updateLedStatusSensor(bool aktif) {
  digitalWrite(PIN_LED_HIJAU, aktif ? HIGH : LOW);
}

void cetakStatusSensorONOFF(unsigned long now) {
  Serial.print(F("["));
  Serial.print(now / 1000);
  Serial.print(F("s] Status Sensor: "));
  Serial.println(sensorAktif ? F("ON (LED Hijau NYALA)") : F("OFF (LED Hijau MATI)"));
}

void bunyiBuzzerPeringatan() {
  tone(PIN_BUZZER, 1200, 250);
}

void bunyiToggleSensor(bool aktif) {
  if (aktif) {
    tone(PIN_BUZZER, 900, 100);
  } else {
    tone(PIN_BUZZER, 500, 120);
  }
}

void terapkanAktuatorSuhu(int kode, bool aktif) {
  if (!aktif) {
    digitalWrite(PIN_LED_BIRU, LOW);
    digitalWrite(PIN_LED_MERAH, LOW);
    return;
  }

  if (kode == 0) {
    digitalWrite(PIN_LED_BIRU, HIGH);
    digitalWrite(PIN_LED_MERAH, LOW);
  } else if (kode == 2) {
    digitalWrite(PIN_LED_BIRU, LOW);
    digitalWrite(PIN_LED_MERAH, HIGH);
  } else {
    digitalWrite(PIN_LED_BIRU, LOW);
    digitalWrite(PIN_LED_MERAH, LOW);
  }
}

void cetakIsiStack() {
  Serial.println(F("===== ISI LOG STACK (TOP -> BOTTOM / LIFO) ====="));
  if (logStack.isEmpty()) {
    Serial.println(F("LogStack kosong."));
  } else {
    for (int i = logStack.size() - 1; i >= 0; i--) {
      int kode = logStack.getKodeAt(i);
      float rata = logStack.getRataAt(i);
      unsigned long wkt = logStack.getWaktuAt(i);
      Serial.print(F("#"));
      Serial.print(i + 1);
      if (i == logStack.size() - 1) Serial.print(F(" [TOP]"));
      Serial.print(F(" | Waktu: "));
      Serial.print(wkt / 1000);
      Serial.print(F("s | Event: "));
      Serial.print(namaStatus(kode));
      if (kode >= 0 && kode <= 2) {
        Serial.print(F(" | Rata-rata: "));
        Serial.print(rata, 1);
        Serial.print(F(" C"));
      }
      Serial.println();
    }
  }
  Serial.println(F("================================================"));
}

void cekPerintahSerial() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();

    if (cmd == "LOG" || cmd == "L") {
      cetakIsiStack();
    } else if (cmd == "POP" || cmd == "P") {
      int pKode;
      float pRata;
      unsigned long pWaktu;
      if (logStack.popTop(pKode, pRata, pWaktu)) {
        Serial.print(F("[POP] Menghapus log teratas -> Waktu: "));
        Serial.print(pWaktu / 1000);
        Serial.print(F("s | Event: "));
        Serial.println(namaStatus(pKode));
      } else {
        Serial.println(F("[POP] Gagal, LogStack sudah kosong."));
      }
    } else if (cmd == "CLEAR" || cmd == "C") {
      logStack.clear();
      Serial.println(F("[CLEAR] Semua riwayat LogStack dikosongkan."));
    } else if (cmd.length() > 0) {
      Serial.println(F("Perintah tersedia: LOG (lihat stack), POP (hapus teratas), CLEAR (kosongkan)"));
    }
  }
}

void cekTombolSensor(unsigned long now) {
  bool reading = digitalRead(PIN_BUTTON);
  if (reading != lastReadingBtn) {
    lastDebounceTime = now;
  }
  if ((now - lastDebounceTime) > DEBOUNCE_DELAY) {
    if (reading != stableBtnState) {
      stableBtnState = reading;
      if (stableBtnState == LOW) {
        sensorAktif = !sensorAktif;
        updateLedStatusSensor(sensorAktif);
        bunyiToggleSensor(sensorAktif);
        cetakStatusSensorONOFF(now);

        if (!sensorAktif) {
          terapkanAktuatorSuhu(-1, false);
          suhuQueue.clear();
          logStack.push(-1, 0.0f, now);
          Serial.println(F("       Batch sampel di-reset | LED Biru & Merah: OFF | AC: STANDBY"));
        } else {
          lastSampleTime = now - SAMPLE_INTERVAL;
          logStack.push(99, 0.0f, now);
          Serial.println(F("       Memulai siklus pengambilan 6 sampel (30 detik)..."));
        }
      }
    }
  }
  lastReadingBtn = reading;
}

void setup() {
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_LED_HIJAU, OUTPUT);
  pinMode(PIN_LED_BIRU, OUTPUT);
  pinMode(PIN_LED_MERAH, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  updateLedStatusSensor(sensorAktif);
  digitalWrite(PIN_LED_BIRU, LOW);
  digitalWrite(PIN_LED_MERAH, LOW);

  Serial.begin(9600);
  Serial.println(F("Sistem Pemantau Suhu Ruangan (Batch 30 Detik) Siap."));
  Serial.println(F("Ketik LOG untuk melihat isi Stack, POP untuk ambil teratas, CLEAR untuk hapus."));
  cetakStatusSensorONOFF(0);
  lastSampleTime = millis() - SAMPLE_INTERVAL;
}

void loop() {
  unsigned long now = millis();
  cekTombolSensor(now);
  cekPerintahSerial();

  if (!sensorAktif) {
    return;
  }

  if (now - lastSampleTime >= SAMPLE_INTERVAL) {
    lastSampleTime = now;
    float suhuBaca = bacaSuhuCelsius();
    suhuQueue.enqueue(suhuBaca);

    Serial.print(F("[Sampel "));
    Serial.print(suhuQueue.getCount());
    Serial.print(F("/"));
    Serial.print(MAX_SAMPEL);
    Serial.print(F("] Waktu: "));
    Serial.print(now / 1000);
    Serial.print(F("s | Suhu terbaca: "));
    Serial.print(suhuBaca, 1);
    Serial.println(F(" C"));

    if (suhuQueue.isFull()) {
      float avgSuhu = suhuQueue.getAverage();
      int kodeStatus = tentukanStatus(avgSuhu);

      terapkanAktuatorSuhu(kodeStatus, true);
      logStack.push(kodeStatus, avgSuhu, now);

      if (kodeStatus == 2) {
        bunyiBuzzerPeringatan();
      }

      Serial.println(F("--- HASIL EVALUASI BATCH 30 DETIK ---"));
      Serial.print(F("Rata-rata 6 Sampel: "));
      Serial.print(avgSuhu, 1);
      Serial.print(F(" C | Status: "));
      Serial.print(namaStatus(kodeStatus));
      Serial.print(F(" | AC: "));
      Serial.println(aksiAC(kodeStatus, true));
      Serial.println(F("-------------------------------------"));

      suhuQueue.clear();
    }
  }
}