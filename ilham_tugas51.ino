#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd1(0x27, 16, 2);

const int ledMerah  = 10;
const int ledKuning = 9;
const int ledHijau  = 8;

struct SensorSuhu {
  int   pinAnalog;
  float suhuCelcius;
  char  namaZona[10];
};

SensorSuhu zona[3] = {
  {A0, 0.0, "Zona 1"},
  {A1, 0.0, "Zona 2"},
  {A2, 0.0, "Zona 3"}
};

const int JUMLAH_ZONA = 3;

SensorSuhu* zonaTampil = zona;

float batasKuning = 30.0;
float batasMerah  = 40.0;

char statusLama[10] = "";

const unsigned long INTERVAL_UPDATE = 1000;
const unsigned long INTERVAL_LCD    = 2000;
const unsigned long INTERVAL_CSV    = 5000;
unsigned long waktuUpdate = 0;
unsigned long waktuLCD    = 0;
unsigned long waktuCSV    = 0;

const int TOTAL_RAM = 2048;

int freeMemory() {
  extern int __heap_start, *__brkval;
  int v;
  return (int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}

void tampilRAM() {
  int sisa = freeMemory();
  Serial.print(F("RAM terpakai: "));
  Serial.print(TOTAL_RAM - sisa);
  Serial.print(F(" byte | Sisa: "));
  Serial.print(sisa);
  Serial.print(F(" byte | Total: "));
  Serial.print(TOTAL_RAM);
  Serial.println(F(" byte"));
}

void tampilInfo() {
  Serial.print(F("sizeof(SensorSuhu)  = "));
  Serial.print(sizeof(SensorSuhu));
  Serial.println(F(" byte"));
  Serial.print(F("sizeof(SensorSuhu*) = "));
  Serial.print(sizeof(SensorSuhu*));
  Serial.println(F(" byte"));
  Serial.print(F("Sisa SRAM (freeMemory) = "));
  Serial.print(freeMemory());
  Serial.println(F(" byte"));
}

float bacaSuhu(int pin) {
  int nilai = analogRead(pin);
  float v = nilai * 5.0 / 1024.0;
  return (v - 0.5) * 100.0;
}

const char* tentukanStatus(float suhu) {
  if (suhu < batasKuning) return "NORMAL";
  if (suhu < batasMerah)  return "WASPADA";
  return "BAHAYA";
}

void aturLED(const char* status) {
  digitalWrite(ledHijau,  strcmp(status, "NORMAL")  == 0);
  digitalWrite(ledKuning, strcmp(status, "WASPADA") == 0);
  digitalWrite(ledMerah,  strcmp(status, "BAHAYA")  == 0);
}

void updateZona(struct SensorSuhu* z) {
  z->suhuCelcius = bacaSuhu(z->pinAnalog);
}

void updateSemuaZona() {
  for (SensorSuhu* p = zona; p < zona + JUMLAH_ZONA; p++) {
    updateZona(p);
  }
}

float hitungRataRata(const struct SensorSuhu* arr, int n) {
  float total = 0;
  for (const SensorSuhu* p = arr; p < arr + n; p++) {
    total += p->suhuCelcius;
  }
  return total / n;
}

struct SensorSuhu* cariZonaTerpanas(struct SensorSuhu* arr, int n) {
  SensorSuhu* maks = arr;
  for (SensorSuhu* p = arr + 1; p < arr + n; p++) {
    if (p->suhuCelcius > maks->suhuCelcius) {
      maks = p;
    }
  }
  return maks;
}

void zonaBerikutnya() {
  zonaTampil++;
  if (zonaTampil == zona + JUMLAH_ZONA) {
    zonaTampil = zona;
  }
}

struct SensorSuhu* cariZona(int nomor) {
  if (nomor < 1 || nomor > JUMLAH_ZONA)
    return NULL;
  return &zona[nomor - 1];
}

void tampilZona(const struct SensorSuhu* z) {
  char baris[17];

  snprintf(baris, sizeof(baris), "%-9s%4dC  ",
           z->namaZona, (int)z->suhuCelcius);
  lcd1.setCursor(0, 0);
  lcd1.print(baris);

  snprintf(baris, sizeof(baris), "Status: %-8s",
           tentukanStatus(z->suhuCelcius));
  lcd1.setCursor(0, 1);
  lcd1.print(baris);
}

void kirimCSV(const struct SensorSuhu* z) {
  char csv[40];
  snprintf(csv, sizeof(csv), "%s,%d,%s",
           z->namaZona,
           (int)z->suhuCelcius,
           tentukanStatus(z->suhuCelcius));
  Serial.println(csv);
}

void kirimLaporan() {
  for (const SensorSuhu* p = zona; p < zona + JUMLAH_ZONA; p++) {
    kirimCSV(p);
  }

  SensorSuhu* terpanas = cariZonaTerpanas(zona, JUMLAH_ZONA);
  char ringkas[48];
  snprintf(ringkas, sizeof(ringkas), "Rata-rata: %d C | Terpanas: %s",
           (int)hitungRataRata(zona, JUMLAH_ZONA), terpanas->namaZona);
  Serial.println(ringkas);
}

void catatJikaBerubah(const char* baru, const struct SensorSuhu* terpanas) {
  if (strcmp(baru, statusLama) != 0) {
    Serial.print(F("Status sistem: "));
    Serial.print(baru);
    Serial.print(F(" (terpanas: "));
    Serial.print(terpanas->namaZona);
    Serial.println(F(")"));
    strncpy(statusLama, baru, sizeof(statusLama) - 1);
    statusLama[sizeof(statusLama) - 1] = '\0';
  }
}

void prosesPerintah() {
  if (!Serial.available()) return;

  char cmd[32];
  int n = Serial.readBytesUntil('\n', cmd, sizeof(cmd) - 1);
  cmd[n] = '\0';
  if (n > 0 && cmd[n - 1] == '\r') cmd[--n] = '\0';
  if (n == 0) return;

  if (strncmp(cmd, "BATAS ", 6) == 0) {
    char *akhir;
    float k = strtod(cmd + 6, &akhir);
    float m = atof(akhir);
    if (k > 0 && m > k) {
      batasKuning = k;
      batasMerah  = m;
      Serial.print(F("Batas diubah: kuning mulai "));
      Serial.print(batasKuning, 1);
      Serial.print(F(" C, merah mulai "));
      Serial.print(batasMerah, 1);
      Serial.println(F(" C"));
    } else {
      Serial.println(F("Format: BATAS <kuning> <merah>, merah harus > kuning > 0"));
    }

  } else if (strncmp(cmd, "NAMA ", 5) == 0) {
    int nomor  = atoi(cmd + 5);
    char *nama = strchr(cmd + 5, ' ');
    if (nama == NULL) {
      Serial.println(F("Format: NAMA <nomor> <nama>"));
      return;
    }
    SensorSuhu* z = cariZona(nomor);
    if (z == NULL) {
      Serial.println(F("Nomor zona harus 1-3"));
      return;
    }
    nama++;
    int panjang   = strlen(nama);
    int kapasitas = sizeof(z->namaZona) - 1;
    if (panjang == 0 || panjang > kapasitas) {
      Serial.println(F("NAMA ditolak: maksimal 9 karakter"));
      return;
    }
    strncpy(z->namaZona, nama, kapasitas);
    z->namaZona[kapasitas] = '\0';
    Serial.print(F("Nama zona "));
    Serial.print(nomor);
    Serial.print(F(" sekarang: "));
    Serial.println(z->namaZona);

  } else if (strcmp(cmd, "INFO") == 0) {
    tampilInfo();

  } else if (strcmp(cmd, "RAM") == 0) {
    tampilRAM();

  } else {
    Serial.println(F("Perintah: BATAS 30 40 | NAMA 1 | INFO | RAM"));
  }
}

void setup() {
  Serial.begin(9600);
  delay(1000);

  pinMode(ledMerah,  OUTPUT);
  pinMode(ledKuning, OUTPUT);
  pinMode(ledHijau,  OUTPUT);

  lcd1.init();
  lcd1.backlight();

  lcd1.setCursor(0, 0);
  lcd1.print(F("Pemantau Suhu"));
 
  Serial.println(F("Pemantau Suhu 3 Zona Ilham dan Messi"));
  delay(1500);
  lcd1.clear();
}

void loop() {
  prosesPerintah();

  unsigned long sekarang = millis();

  if (sekarang - waktuUpdate >= INTERVAL_UPDATE) {
    waktuUpdate = sekarang;

    updateSemuaZona();

    SensorSuhu* terpanas = cariZonaTerpanas(zona, JUMLAH_ZONA);
    const char* status = tentukanStatus(terpanas->suhuCelcius);
    aturLED(status);
    catatJikaBerubah(status, terpanas);
  }

  if (sekarang - waktuLCD >= INTERVAL_LCD) {
    waktuLCD = sekarang;
    tampilZona(zonaTampil);
    zonaBerikutnya();
  }

  if (sekarang - waktuCSV >= INTERVAL_CSV) {
    waktuCSV = sekarang;
    kirimLaporan();
  }
}