# ESP32-C3 DNS Ad Blocker

ESP32-C3 par bana ek simple DNS-based ad blocker. Ye DNS queries receive karta hai, blocklist wale domains ko `0.0.0.0` par redirect karta hai, aur baaki queries ko `1.1.1.1` par forward karke jawab wapas deta hai.

## Kaise kaam karta hai

1. Laptop ka DNS ESP32 ki IP par set hota hai.
2. Browser domain ka IP poochta hai, jaise `doubleclick.net`.
3. ESP32 domain check karta hai:
   - Blocklist mein hai to `0.0.0.0` bhejta hai.
   - Nahi hai to query `1.1.1.1` ko forward karke jawab wapas deta hai.
4. Subdomain matching bhi hoti hai. `doubleclick.net` block hone par `pubads.g.doubleclick.net` bhi block hota hai.

## Hardware

- ESP32-C3 development board (SuperMini ya DevKitM-1)
- USB data cable
- Phone hotspot (2.4 GHz, WPA2-Personal)

## Software

- Arduino IDE 2.x
- ESP32 board package (Espressif)

## Setup

1. Arduino IDE mein ESP32-C3 board select karo.
2. **Tools > USB CDC On Boot > Enabled** karo.
3. `addblocker/addblocker.ino` mein apna Wi-Fi SSID aur password daalo.
4. Upload karo, phir board ka RST dabao.
5. Serial Monitor (115200 baud) mein `ESP32 IP:` note karo.

## Testing

Command Prompt mein:

```
nslookup google.com <ESP32_IP>
nslookup doubleclick.net <ESP32_IP>
```

- `google.com` par ek IP aana chahiye.
- `doubleclick.net` par `0.0.0.0` aana chahiye.

## Laptop ka DNS set karna (Windows)

Settings > Network & Internet > Wi-Fi > (network) > Hardware properties > DNS server assignment > Edit > Manual, IPv4 On, Preferred DNS mein ESP32 ka IP.

Testing ke baad DNS ko **Automatic** par wapas karna zaroori hai.

## Limitations

- DNS level par kaam karta hai, isliye page ke andar ke first-party ads (jo site ke apne domain se aate hain) block nahi hote. Iske liye uBlock Origin jaisa browser extension behtar hai.
- Blocklist abhi chhoti hai.
- Ek waqt mein ek hi query forward hoti hai, isliye browsing kabhi slow lag sakti hai.

## Aage ka kaam

- Non-blocking DNS handling (ek saath kai queries)
- Blocklist ko flash memory mein load karna (StevenBlack hosts file)
- DNS caching

## License

MIT

## Demo

Watch the demo video on LinkedIn: [ESP32 DNS Ad Blocker demo](https://www.linkedin.com/posts/iqra-saleem-747a57433_esp32-iot-dns-ugcPost-7538874330177425408-e0gI/?utm_source=share&utm_medium=member_desktop&rcm=ACoAAG2csGcBe8lnGQJtxzS7ZfdaoWztLpk7wng)
