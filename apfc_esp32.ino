#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const int PIN_VIN = 34;
const int PIN_NODE = 35;
const int CAP_PIN[3] = {25, 26, 27};
const int N = 1500;

uint16_t vin[N], vn[N];
uint32_t tin[N], tn[N];
Adafruit_SSD1306 oled(128, 64, &Wire, -1);

void setCaps(int count) {
  for (int i = 0; i < 3; i++) {
    if (i < count) {
      digitalWrite(CAP_PIN[i], LOW);
      pinMode(CAP_PIN[i], OUTPUT);
    } else {
      pinMode(CAP_PIN[i], INPUT);
    }
  }
  delay(200);
}

void sample() {
  for (int i = 0; i < N; i++) {
    tin[i] = micros(); vin[i] = analogRead(PIN_VIN);
    tn[i] = micros();  vn[i] = analogRead(PIN_NODE);
  }
}

bool measure(float &pf, float &freq, bool &lagging) {
  sample();
  float mean = 0;
  for (int i = 0; i < N; i++) mean += vn[i];
  mean /= N;

  // frequency from rising crossings of the mean, with hysteresis
  bool armed = false;
  int cycles = -1;
  float first = 0, last = 0;
  for (int i = 1; i < N; i++) {
    if (vn[i] < mean - 100) armed = true;
    if (armed && vn[i] >= mean && vn[i - 1] < mean) {
      float frac = (mean - vn[i - 1]) / (vn[i] - vn[i - 1]);
      float t = (tn[i - 1] - tn[0]) + frac * (tn[i] - tn[i - 1]);
      if (cycles < 0) first = t;
      last = t;
      cycles++;
      armed = false;
    }
  }
  if (cycles < 5) return false;
  freq = cycles * 1e6 / (last - first);

  // use whole cycles only
  float period = 1e6 / freq;
  float span = floor((tn[N - 1] - tin[0]) / period) * period;
  float mIn = 0, mNode = 0;
  int n = 0;
  while (n < N && tn[n] - tin[0] < span) {
    mIn += vin[n]; mNode += vn[n]; n++;
  }
  mIn /= n; mNode /= n;

  float w = 2 * PI * freq * 1e-6;
  float ir = 0, ii = 0, vr = 0, vi = 0;
  for (int k = 0; k < n; k++) {
    float a = w * (tin[k] - tin[0]);
    float b = w * (tn[k] - tin[0]);
    float x = vin[k] - mIn, y = vn[k] - mNode;
    ir += x * cos(a); ii -= x * sin(a);
    vr += y * cos(b); vi -= y * sin(b);
  }
  ir -= vr; ii -= vi;              // current is proportional to Vin - Vnode
  if (sqrt(ir * ir + ii * ii) * 2 / n < 10) return false;

  float phi = atan2(vi, vr) - atan2(ii, ir);
  pf = fabs(cos(phi));
  lagging = sin(phi) > 0;
  return true;
}

void show(const char *title, float pf, float f, bool lag, int caps) {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.print(title);
  oled.setTextSize(3);
  oled.setCursor(0, 16);
  oled.print(pf, 2);
  oled.setTextSize(1);
  oled.setCursor(0, 46);
  oled.print(lag ? "Lagging  " : "Leading  ");
  oled.print(f, 0); oled.print(" Hz");
  oled.setCursor(0, 56);
  oled.print("Capacitors: "); oled.print(caps);
  oled.display();
}

void message(const char *m) {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.println(m);
  oled.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found");
    while (true) delay(1000);
  }
  oled.setTextColor(SSD1306_WHITE);
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
}

void loop() {
  float pf, f, bestPf = -1, bestF = 0;
  bool lag, bestLag = false;
  int best = 0;

  setCaps(0);
  if (!measure(pf, f, lag)) { message("No signal"); delay(1000); return; }
  show("Initial PF", pf, f, lag, 0);
  delay(5000);

  for (int c = 0; c <= 3; c++) {
    setCaps(c);
    if (!measure(pf, f, lag)) continue;
    Serial.printf("caps=%d pf=%.3f f=%.1f %s\n", c, pf, f, lag ? "lag" : "lead");
    if (pf > bestPf) { bestPf = pf; bestF = f; bestLag = lag; best = c; }
  }
  if (bestPf < 0) return;
  setCaps(best);
  show("Corrected PF", bestPf, bestF, bestLag, best);
  delay(8000);
}
