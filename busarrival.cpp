#include "Particle.h"
#include "HttpClient.h"
#include "ArduinoJson.h"

HttpClient http;

http_header_t headers[] = {
    { "accept", "application/json" },
    { NULL, NULL }
};

http_request_t request;
http_response_t response;

String busStopCode = "83139"; // kode halte

// --- Fallback parser kalau server kirim string ISO (optional) ---
int minutesFromIso(const char* iso) {
    if (!iso) return -1;
    size_t len = strlen(iso);
    if (len < 19) return -1;

    // Ambil "YYYY-MM-DDTHH:MM:SS"
    char dt[20];
    strncpy(dt, iso, 19);
    dt[19] = '\0';

    int Y, M, D, h, m, s;
    if (sscanf(dt, "%d-%d-%dT%d:%d:%d", &Y, &M, &D, &h, &m, &s) != 6) return -1;

    // Hitung offset timezone jika ada, contoh "+08:00" atau "-07:00"
    int sign = 0, tzh = 0, tzm = 0;
    if (len >= 25 && (iso[19] == '+' || iso[19] == '-')) {
        sign = (iso[19] == '+') ? +1 : -1;
        if (sscanf(iso + 20, "%2d:%2d", &tzh, &tzm) != 2) { tzh = 0; tzm = 0; }
    }

    struct tm t = {0};
    t.tm_year = Y - 1900;
    t.tm_mon  = M - 1;
    t.tm_mday = D;
    t.tm_hour = h;
    t.tm_min  = m;
    t.tm_sec  = s;

    time_t now = Time.now();         // UTC
    time_t target = mktime(&t);      // dianggap local; kita koreksi offset manual
    long tzsec = sign * (tzh * 3600L + tzm * 60L);

    long diffMin = (long)((target - now) + tzsec) / 60L;
    return diffMin >= 0 ? (int)diffMin : -1;
}

// Konversi JsonVariant ke menit ke depan (ms → menit, atau ISO → menit)
int toMinutes(JsonVariant v) {
    if (v.isNull()) return -1;

    // Angka (ms)
    if (v.is<long>() || v.is<long long>() || v.is<unsigned long>() || v.is<double>()) {
        long ms = v.as<long>();              // konversi paksa ke long
        return (ms >= 0) ? (int)(ms / 60000) : -1;
    }

    // String (ISO 8601)
    if (v.is<const char*>()) {
        const char* s = v.as<const char*>();
        return minutesFromIso(s);
    }

    return -1;
}

void setup() {
    Serial.begin(9600);
    waitFor(Serial.isConnected, 10000);
    Serial.println("=== Bus Arrival Monitor ===");

    WiFi.on();
    WiFi.connect();
    while (WiFi.connecting()) { Serial.print("."); delay(500); }
    Serial.println("\nWiFi connected!");

    Particle.syncTime();                   // pastikan waktu sinkron
    waitUntil(Particle.syncTimeDone);
}

void loop() {
    request.hostname = "192.168.100.39";   // ganti sesuai IPv4 laptop
    request.port = 3000;
    request.path = "/bus-arrival?busStopCode=" + busStopCode;

    Serial.println("\n=== Debug Request ===");
    Serial.print("Requesting: http://"); Serial.print(request.hostname);
    Serial.print(":"); Serial.print(request.port); Serial.println(request.path);

    http.get(request, response, headers);

    if (response.status == 200) {
        // Debug: lihat raw JSON yang diterima Photon
        Serial.println("=== RAW RESPONSE ===");
        Serial.println(response.body);

        DynamicJsonDocument doc(4096);
        DeserializationError err = deserializeJson(doc, response.body.c_str());
        if (err) {
            Serial.print("[Error] JSON parse: "); Serial.println(err.c_str());
        } else {
            JsonArray services = doc["services"].as<JsonArray>();
            for (JsonObject svc : services) {
                const char* no = svc["no"] | "N/A";
                int m1 = toMinutes(svc["next"]);
                int m2 = toMinutes(svc["next2"]);
                int m3 = toMinutes(svc["next3"]);

                // Tampilan simpel: "Bus 15 → 5 min, 12 min, N/A"
                auto fmt = [](int m) -> String {
                    return (m >= 0) ? String(m) + " min" : String("N/A");
                };

                Serial.printf("Bus %s → %s, %s, %s\n",
                              no, fmt(m1).c_str(), fmt(m2).c_str(), fmt(m3).c_str());
            }
        }
    } else {
        Serial.println("[Error] Gagal ambil data dari API");
        Serial.printf("Status: %d\n", response.status);
        Serial.println(response.body);
    }

    delay(15000);
}
