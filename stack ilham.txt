Kodingan_101032500241_101032500199_p6

#include <Keypad.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define MAX_STACK 8
#define PIN_TMP A0
#define PIN_BTN1 10
#define PIN_BTN2 11
#define DEBOUNCE_MS 50UL
#define DURASI_PESAN 1500UL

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

float stackData[MAX_STACK];
int top = -1;

long inputAngka = 0;
int inputDigit = 0;
bool perubahan = true;

const __FlashStringHelper *teksPesan = NULL;
unsigned long pesanMulai = 0;
bool pesanAktif = false;

bool stateBtn1 = LOW, stateBtn2 = LOW;
unsigned long ubahBtn1 = 0, ubahBtn2 = 0;

void tampilPesan(const __FlashStringHelper *teks);

bool isEmpty() {
  return top == -1;
}

bool isFull() {
  return top == MAX_STACK - 1;
}

int stackSize() {
  return top + 1;
}

bool push(float value) {
  if (isFull()) {
    tampilPesan(F("Stack PENUH!"));
    return false;
  }
  top++;
  stackData[top] = value;
  if (top == MAX_STACK - 2) tampilPesan(F("Sisa 1 slot!"));
  return true;
}

float pop() {
  if (isEmpty()) {
    tampilPesan(F("Stack KOSONG!"));
    return NAN;
  }
  float value = stackData[top];
  top--;
  return value;
}

float peek() {
  if (isEmpty()) return NAN;
  return stackData[top];
}

void clearStack() {
  top = -1;
}

void swapTop() {
  if (stackSize() < 2) {
    tampilPesan(F("Butuh 2 angka!"));
    return;
  }
  float tmp = stackData[top];
  stackData[top] = stackData[top - 1];
  stackData[top - 1] = tmp;
}

void tampilPesan(const __FlashStringHelper *teks) {
  teksPesan = teks;
  pesanMulai = millis();
  pesanAktif = true;
  perubahan = true;
}

void prosesOperator(char op) {
  if (stackSize() < 2) {
    tampilPesan(F("Butuh 2 angka!"));
    return;
  }
  float b = pop();
  float a = pop();
  float hasil;

  if (op == 'A') hasil = a + b;
  else if (op == 'B') hasil = a - b;
  else if (op == 'C') hasil = a * b;
  else {
    if (b == 0) {
      push(a); push(b);
      tampilPesan(F("Bagi dgn nol!"));
      return;
    }
    hasil = a / b;
  }
  push(hasil);
}

void prosesKey(char k) {
  if (k >= '0' && k <= '9') {
    if (k == '0' && inputDigit == 0) {
      swapTop();
    } else if (inputDigit < 5) {
      inputAngka = inputAngka * 10 + (k - '0');
      inputDigit++;
    }
  } else if (k == '*') {
    if (inputDigit > 0) {
      if (push((float)inputAngka)) {
        inputAngka = 0; inputDigit = 0;
      }
    } else if (!isEmpty()) push(peek());
  } else if (k == '#') {
    if (inputDigit > 0) {
      inputAngka /= 10; inputDigit--;
    } else pop();
  } else {
    if (inputDigit > 0) {
      if (!push((float)inputAngka)) return;
      inputAngka = 0; inputDigit = 0;
    }
    prosesOperator(k);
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

void pushSuhu() {
  float volt = analogRead(PIN_TMP) * 5.0 / 1024.0;
  float suhu = (volt - 0.5) * 100.0;
  push(suhu);
}

void tulisBaris(char *buf, int level, bool ada, float v) {
  char angka[16];
  for (int i = 0; i < 16; i++) buf[i] = ' ';
  buf[16] = '\0';
  buf[0] = '0' + level;
  buf[1] = ':';
  if (!ada) return;
  dtostrf(v, 8, 2, angka);
  int n = strlen(angka);
  if (n > 8) n = 8;
  for (int i = 0; i < n; i++) buf[3 + i] = angka[i];
}

void updateLCD() {
  char baris0[17], baris1[17];
  char jml[6];

  if (inputDigit > 0) {
    tulisBaris(baris0, 1, !isEmpty(), peek());
    for (int i = 0; i < 16; i++) baris1[i] = ' ';
    baris1[16] = '\0';
    baris1[0] = '>';
    char t[8];
    ltoa(inputAngka, t, 10);
    for (int i = 0; t[i] != '\0'; i++) baris1[1 + i] = t[i];
  } else {
    bool ada2 = stackSize() >= 2;
    tulisBaris(baris0, 2, ada2, ada2 ? stackData[top - 1] : 0);
    tulisBaris(baris1, 1, !isEmpty(), peek());
  }

  snprintf(jml, sizeof(jml), "[%d]", stackSize());
  int len = strlen(jml);
  for (int i = 0; i < len; i++) baris0[16 - len + i] = jml[i];

  lcd.setCursor(0, 0);
  lcd.print(baris0);

  lcd.setCursor(0, 1);
  if (pesanAktif) {
    lcd.print(F("                "));
    lcd.setCursor(0, 1);
    lcd.print(teksPesan);
  } else {
    lcd.print(baris1);
  }
}

void printStack() {
  Serial.print(F("Stack ["));
  Serial.print(stackSize());
  Serial.println(F("] top -> bottom:"));
  if (isEmpty()) {
    Serial.println(F("  (kosong)"));
  } else {
    for (int i = top; i >= 0; i--) {
      Serial.print(F("  "));
      Serial.print(i + 1);
      Serial.print(F(": "));
      Serial.println(stackData[i], 2);
    }
  }
  Serial.println(F("---------------"));
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_BTN1, INPUT);
  pinMode(PIN_BTN2, INPUT);
  lcd.init();
  lcd.backlight();
}

void loop() {
  char k = keypad.getKey();
  if (k) {
    prosesKey(k);
    perubahan = true;
  }

  if (tepiNaik(PIN_BTN1, stateBtn1, ubahBtn1)) {
    pushSuhu();
    perubahan = true;
  }

  if (tepiNaik(PIN_BTN2, stateBtn2, ubahBtn2)) {
    clearStack();
    inputAngka = 0;
    inputDigit = 0;
    perubahan = true;
  }

  if (pesanAktif && (millis() - pesanMulai >= DURASI_PESAN)) {
    pesanAktif = false;
    perubahan = true;
  }

  if (perubahan) {
    updateLCD();
    printStack();
    perubahan = false;
  }
}
