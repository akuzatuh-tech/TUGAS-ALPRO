#include <Keypad.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define MAX_LOG 15
#define PIN_TMP A0
#define PIN_BTN1 10
#define PIN_BTN2 11
#define DEBOUNCE_MS 50UL
#define DURASI_PESAN 1500UL
#define INTERVAL_LOG 10000UL

LiquidCrystal_I2C lcd(0x27, 16, 2);

const byte BARIS = 4, KOLOM = 4;
char peta[BARIS][KOLOM] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
byte pinBaris[BARIS] = {9, 8, 7, 6};
byte pinKolom[KOLOM] = {5, 4, 3, 2};
Keypad keypad = Keypad(makeKeymap(peta), pinBaris, pinKolom, BARIS, KOLOM);

struct Node {
  int nomor;
  float suhu;
  unsigned long detik;
  Node* next;
};

Node* head = NULL;
Node* cursor = NULL;
int jumlahNode = 0;
int nomorBerikut = 1;
bool autoLog = false;
unsigned long waktuLogTerakhir = 0;

bool perubahan = true;
const __FlashStringHelper *teksPesan = NULL;
unsigned long pesanMulai = 0;
bool pesanAktif = false;

bool stateBtn1 = LOW, stateBtn2 = LOW;
unsigned long ubahBtn1 = 0, ubahBtn2 = 0;

void tampilPesan(const __FlashStringHelper *teks) {
  teksPesan = teks;
  pesanMulai = millis();
  pesanAktif = true;
  perubahan = true;
}

float bacaSuhu() {
  float volt = analogRead(PIN_TMP) * 5.0 / 1024.0;
  return (volt - 0.5) * 100.0;
}

void isiBaris(char *buf, const char *teks) {
  for (int i = 0; i < 16; i++) buf[i] = ' ';
  buf[16] = '\0';
  for (int i = 0; i < 16 && teks[i] != '\0'; i++) buf[i] = teks[i];
}

struct Node* createNode(float suhu) {
  Node* newNode = (Node*) malloc(sizeof(Node));
  if (newNode == NULL) {
    return NULL;
  }
  newNode->nomor = nomorBerikut;
  newNode->suhu = suhu;
  newNode->detik = millis() / 1000;
  newNode->next = NULL;
  return newNode;
}

void deleteAtBeginning() {
  if (head == NULL)
    return;

  Node* temp = head;
  head = head->next;

  if (cursor == temp)
    cursor = head;

  free(temp);
  jumlahNode--;
}

void insertAtEnd(float suhu) {
  if (jumlahNode >= MAX_LOG) {
    deleteAtBeginning();
  }
  Node* newNode = createNode(suhu);
  if (newNode == NULL) {
    tampilPesan(F("Memori habis!"));
    return;
  }
  nomorBerikut++;

  if (head == NULL) {
    head = newNode;
  } else {
    Node* temp = head;
    while (temp->next != NULL) {
      temp = temp->next;
    }
    temp->next = newNode;
  }
  jumlahNode++;
  if (cursor == NULL) cursor = newNode;
}

void catatSuhu() {
  insertAtEnd(bacaSuhu());
}

struct Node* getNodeAt(int posisi) {
  Node* temp = head;
  int i = 1;
  while (temp != NULL && i < posisi) {
    temp = temp->next;
    i++;
  }
  return temp;
}

int posisiCursor() {
  int i = 1;
  Node* temp = head;
  while (temp != NULL) {
    if (temp == cursor) return i;
    temp = temp->next;
    i++;
  }
  return 0;
}

bool deleteNode(struct Node* target) {
  if (head == NULL || target == NULL) return false;

  if (target == head) {
    deleteAtBeginning();
    return true;
  }

  Node* prev = head;
  while (prev->next != NULL && prev->next != target) {
    prev = prev->next;
  }
  if (prev->next == NULL) return false;

  prev->next = target->next;
  if (cursor == target) {
    cursor = (target->next != NULL) ? target->next : head;
  }
  free(target);
  jumlahNode--;
  return true;
}

void clearList() {
  Node* temp = head;
  while (temp != NULL) {
    Node* berikut = temp->next;
    free(temp);
    temp = berikut;
  }
  head = NULL;
  cursor = NULL;
  jumlahNode = 0;
}

void printList() {
  Serial.print(F("LOG: "));
  Node* temp = head;
  while (temp != NULL) {
    Serial.print(F("#"));
    Serial.print(temp->nomor);
    Serial.print(F("("));
    Serial.print(temp->suhu, 1);
    Serial.print(F(") -> "));
    temp = temp->next;
  }
  Serial.println(F("NULL"));
  Serial.print(F("     | node="));
  Serial.println(jumlahNode);
}

void hitungStatistik() {
  if (head == NULL) {
    tampilPesan(F("Log Kosong!"));
    return;
  }
  float minS = head->suhu, maxS = head->suhu, total = 0;
  int n = 0;
  Node* temp = head;
  while (temp != NULL) {
    if (temp->suhu < minS) minS = temp->suhu;
    if (temp->suhu > maxS) maxS = temp->suhu;
    total += temp->suhu;
    n++;
    temp = temp->next;
  }
  float rata = total / n;

  char sMin[10], sMax[10], sAvg[10], teks[24];
  char baris0[17], baris1[17];
  dtostrf(minS, 1, 1, sMin);
  dtostrf(maxS, 1, 1, sMax);
  dtostrf(rata, 1, 2, sAvg);

  snprintf(teks, sizeof(teks), "Mn%s Mx%s", sMin, sMax);
  isiBaris(baris0, teks);
  snprintf(teks, sizeof(teks), "Avg%s n=%d", sAvg, n);
  isiBaris(baris1, teks);

  lcd.setCursor(0, 0);
  lcd.print(baris0);
  lcd.setCursor(0, 1);
  lcd.print(baris1);
  delay(3000);
}

void prosesKeyLog(char k) {
  if (k >= '1' && k <= '9') {
    Node* n = getNodeAt(k - '0');
    if (n != NULL) cursor = n;
    else tampilPesan(F("Node tdk ada"));
  } else if (k == 'A') {
    catatSuhu();
    tampilPesan(F("Log ditambahkan"));
  } else if (k == 'B') {
    if (deleteNode(cursor)) tampilPesan(F("Node dihapus"));
    else tampilPesan(F("Log kosong"));
  } else if (k == 'C') {
    hitungStatistik();
  } else if (k == 'D') {
    clearList();
    tampilPesan(F("Log di-CLEAR"));
  } else if (k == '#') {
    autoLog = !autoLog;
    if (autoLog) tampilPesan(F("AUTO Log ON"));
    else tampilPesan(F("AUTO Log OFF"));
  }
}

bool tepiNaik(uint8_t pin, bool &state, unsigned long &lastChange) {
  bool baca = digitalRead(pin);
  if (baca != state && (millis() - lastChange) > DEBOUNCE_MS) {
    state = baca;
    lastChange = millis();
    return (baca == HIGH);
  }
  return false;
}

void updateLCD() {
  char baris0[17], baris1[17];
  char teks[24];

  snprintf(teks, sizeof(teks), "LOG %d/%d %s", posisiCursor(), jumlahNode, autoLog ? "AUTO" : "");
  isiBaris(baris0, teks);

  lcd.setCursor(0, 0);
  lcd.print(baris0);

  if (pesanAktif) {
    lcd.setCursor(0, 1);
    lcd.print(F("                "));
    lcd.setCursor(0, 1);
    lcd.print(teksPesan);
    return;
  }

  if (cursor != NULL) {
    char suhuStr[10];
    dtostrf(cursor->suhu, 1, 1, suhuStr);
    snprintf(teks, sizeof(teks), "#%d %sC %lus", cursor->nomor, suhuStr, cursor->detik);
    isiBaris(baris1, teks);
  } else {
    isiBaris(baris1, "Log Kosong");
  }
  lcd.setCursor(0, 1);
  lcd.print(baris1);
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BTN1, INPUT);
  pinMode(PIN_BTN2, INPUT);
  lcd.init();
  lcd.backlight();
  tampilPesan(F("Sistem Siap"));
}

void loop() {
  if (autoLog && (millis() - waktuLogTerakhir >= INTERVAL_LOG)) {
    waktuLogTerakhir = millis();
    catatSuhu();
    perubahan = true;
  }

  char k = keypad.getKey();
  if (k) {
    prosesKeyLog(k);
    perubahan = true;
  }

  if (tepiNaik(PIN_BTN1, stateBtn1, ubahBtn1)) {
    if (cursor != NULL) {
      cursor = cursor->next;
      if (cursor == NULL) cursor = head;
    }
    perubahan = true;
  }

  if (tepiNaik(PIN_BTN2, stateBtn2, ubahBtn2)) {
    catatSuhu();
    tampilPesan(F("Log ditambahkan"));
    perubahan = true;
  }

  if (pesanAktif && (millis() - pesanMulai >= DURASI_PESAN)) {
    pesanAktif = false;
    perubahan = true;
  }

  if (perubahan) {
    updateLCD();
    printList();
    perubahan = false;
  }
}
