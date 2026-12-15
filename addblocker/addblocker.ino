#include <WiFi.h>
#include <WiFiUdp.h>
#include <string.h>

// ====== WI-FI SETTINGS ======
// Apna Wi-Fi / hotspot ka naam aur password yahan daalo.
// GitHub par push karne se pehle ise placeholder hi rehne do.
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

WiFiUDP udp;            // client se queries sunne ke liye (port 53)
WiFiUDP upstream;       // 1.1.1.1 se baat karne ke liye
const int DNS_PORT = 53;
const int UPSTREAM_LOCAL_PORT = 5354;
const IPAddress UPSTREAM_DNS(1, 1, 1, 1);

uint8_t buffer[512];        // client ka query
uint8_t reply[512];         // blocked reply
uint8_t upstreamReply[512]; // 1.1.1.1 ka jawab

// ====== BLOCKLIST ======
// Root domains likho. Subdomain bhi apne aap block honge
// (jaise doubleclick.net se pubads.g.doubleclick.net).
const char* blocklist[] = {
  "doubleclick.net",
  "googleadservices.com",
  "adservice.google.com",
  "ads.example.com",
  "ap.lijit.com",
  "sync.srv.stackadapt.com",
  "gw-iad-bid.ymmobi.com",
  "tsdtocl.com",
  "googlesyndication.com",
  "adnxs.com",
  "criteo.com",
  "taboola.com",
  "outbrain.com",
  "scorecardresearch.com",
  "adsafeprotected.com",
  "sharethrough.com",
  "trustarc.com",
  "googletagservices.com",
  "nel.goog"
};
const int BLOCKLIST_SIZE = sizeof(blocklist) / sizeof(blocklist[0]);

// Query packet se domain name nikalta hai (jaise "doubleclick.net")
String parseDomain(uint8_t *buf, int len) {
  String domain = "";
  int pos = 12;  // DNS header ke 12 bytes ke baad question shuru hota hai
  while (pos < len && buf[pos] != 0) {
    int labelLen = buf[pos];
    pos++;
    for (int i = 0; i < labelLen && pos < len; i++) {
      domain += (char)buf[pos++];
    }
    domain += '.';
  }
  if (domain.length() > 0) domain.remove(domain.length() - 1);
  return domain;
}

// Exact match ya subdomain match
bool isBlocked(String name) {
  for (int i = 0; i < BLOCKLIST_SIZE; i++) {
    String entry = blocklist[i];
    if (name == entry) return true;
    if (name.endsWith("." + entry)) return true;
  }
  return false;
}

// Blocked domain ke liye 0.0.0.0 wala jawab banata hai
int buildBlockedReply(uint8_t *q, int qlen, uint8_t *r) {
  memcpy(r, q, qlen);

  int pos = 12;
  while (pos < qlen && q[pos] != 0) pos += q[pos] + 1;
  int qtypeOffset = pos + 1;
  uint16_t qtype = 0;
  if (qtypeOffset + 1 < qlen) {
    qtype = (q[qtypeOffset] << 8) | q[qtypeOffset + 1];
  }

  r[2] = 0x81;  // response, recursion desired
  r[3] = 0x80;  // recursion available

  int n = qlen;
  if (qtype == 1) {  // A record (IPv4): 0.0.0.0 bhejo
    r[6] = 0x00; r[7] = 0x01;  // ANCOUNT = 1
    uint8_t ans[] = {
      0xC0, 0x0C,              // naam: offset 12 ka pointer
      0x00, 0x01,              // type A
      0x00, 0x01,              // class IN
      0x00, 0x00, 0x00, 0x3C,  // TTL = 60 seconds
      0x00, 0x04,              // data length = 4
      0x00, 0x00, 0x00, 0x00   // IP 0.0.0.0
    };
    memcpy(r + n, ans, sizeof(ans));
    n += sizeof(ans);
  } else {  // AAAA ya dusra type: koi answer nahi
    r[6] = 0x00; r[7] = 0x00;
  }
  return n;
}

// Query ko 1.1.1.1 par bhejta hai aur sahi Transaction ID wala jawab wait karta hai
int forwardQuery(uint8_t *q, int qlen, uint8_t *out) {
  upstream.beginPacket(UPSTREAM_DNS, 53);
  upstream.write(q, qlen);
  upstream.endPacket();

  unsigned long start = millis();
  while (millis() - start < 3000) {
    int size = upstream.parsePacket();
    if (size > 0) {
      int n = upstream.read(out, 512);
      if (n >= 2 && out[0] == q[0] && out[1] == q[1]) {
        return n;
      }
    }
    delay(1);
  }
  return 0;
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected!");
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());
  WiFi.setSleep(false);  // Wi-Fi sleep band, taaki ESP32 hamesha reply de

  udp.begin(DNS_PORT);
  upstream.begin(UPSTREAM_LOCAL_PORT);
  Serial.println("DNS listener started on port 53");
}

void loop() {
  int packetSize = udp.parsePacket();
  if (packetSize <= 0) return;

  int len = udp.read(buffer, sizeof(buffer));

  // Jawab bhejne ke liye client ka address pehle save karo
  IPAddress clientIP = udp.remoteIP();
  uint16_t clientPort = udp.remotePort();

  String name = parseDomain(buffer, len);
  Serial.print("Domain: ");
  Serial.println(name);

  if (isBlocked(name)) {
    int replyLen = buildBlockedReply(buffer, len, reply);
    udp.beginPacket(clientIP, clientPort);
    udp.write(reply, replyLen);
    udp.endPacket();
    Serial.println("BLOCKED -> 0.0.0.0 bheja");
  } else {
    int n = forwardQuery(buffer, len, upstreamReply);
    if (n > 0) {
      udp.beginPacket(clientIP, clientPort);
      udp.write(upstreamReply, n);
      udp.endPacket();
      Serial.println("Allowed -> 1.1.1.1 ka jawab relay kiya");
    } else {
      Serial.println("Allowed, par 1.1.1.1 se jawab nahi aaya (mobile data on hai?)");
    }
  }
  Serial.println();
}
