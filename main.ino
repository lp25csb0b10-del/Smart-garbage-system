#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <algorithm>

const char* ssid = "realme P3x 5G r9zf";
const char* password = "uswc3659";

String token = "8532659514:AAG1VYMC-XLHsXLDAK8PtRW01jbWKpxqdFU";
String chat = "8328260227";

WiFiClientSecure c;

#define t D1
#define e D2
#define led D5
#define h 25
#define rmax 20

int prev = -1;

void setup() {
  Serial.begin(115200);
  pinMode(t, OUTPUT);
  pinMode(e, INPUT);
  pinMode(led, OUTPUT);
  digitalWrite(led, LOW);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  c.setInsecure();
}

float dist() {
  digitalWrite(t, LOW);
  delayMicroseconds(2);
  digitalWrite(t, HIGH);
  delayMicroseconds(10);
  digitalWrite(t, LOW);

  long d = pulseIn(e, HIGH, 30000);
  if (d == 0) return 999.0;
  return d * 0.034 / 2.0;
}

String enc(String s) {
  s.replace(" ", "%20");
  s.replace(">", "%3E");
  s.replace("<", "%3C");
  s.replace("!", "%21");
  s.replace("(", "%28");
  s.replace(")", "%29");
  s.replace(".", "%2E");
  s.replace(",", "%2C");
  return s;
}

void send(String m) {
  bool ok = false;
  for (int i = 0; i < 3; i++) {
    if (c.connect("api.telegram.org", 443)) {
      ok = true;
      break;
    }
    delay(1000);
  }
  if (!ok) return;

  String msg = enc(m);
  String url = "/bot" + token + "/sendMessage?chat_id=" + chat + "&text=" + msg;

  c.print(String("GET ") + url + " HTTP/1.1\r\n" +
          "Host: api.telegram.org\r\n" +
          "Connection: close\r\n\r\n");

  unsigned long t1 = millis();
  while (c.available() == 0) {
    if (millis() - t1 > 5000) {
      c.stop();
      return;
    }
  }
  c.stop();
}

void loop() {
  float a[10];
  bool ok = true;

  for (int i = 0; i < 10; i++) {
    int r = 0;
    float d = 999.0;

    while (d >= 998.0 && r < rmax) {
      d = dist();
      if (d >= 998.0) {
        r++;
        delay(500);
      }
    }

    if (d >= 998.0) {
      ok = false;
      break;
    }

    a[i] = d;
    if (i < 9) delay(3000);
  }

  if (!ok) {
    delay(10000);
    return;
  }

  std::sort(a, a + 10);
  float m = (a[4] + a[5]) / 2.0;
  float p = ((h - m) / (float)h) * 100.0;
  p = constrain(p, 0.0, 100.0);

  if (p >= 80.0) {
    digitalWrite(led, HIGH);
  } else {
    digitalWrite(led, LOW);
  }

  int level = 0;
  String msg = "";

  if (p >= 80.0) {
    level = 2;
    msg = "Bin is FULL";
  } else if (p >= 50.0) {
    level = 1;
    msg = "Bin is HALF";
  } else {
    level = 0;
    msg = "Bin is EMPTY";
  }

  if (level != prev) {
    send(msg);
    prev = level;
  }

  delay(1000);
}
