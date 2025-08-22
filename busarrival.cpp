#include "Particle.h"
#include "HttpClient.h"
#include "ArduinoJson.h"

// =======================
// API LTA Datamall
// =======================
HttpClient http;

http_header_t headers[] = {
    { "AccountKey", "eD3ZWKbYRxSoUt8cWzTWRw==" },
    { "accept", "application/json" },
    { NULL, NULL } // Penutup wajib
};

http_request_t request;
http_response_t response;

String busStopCode = "83139";   // contoh kode halte bus SG

// =======================
// Fungsi hitung selisih menit
// =======================
int calcMinutes(const char* isoTime) {
    if (isoTime == nullptr || strlen(isoTime) == 0) return -1;

    int year, month, day, hour, minute, second;
    if (sscanf(isoTime, "%d-%d-%dT%d:%d:%d",
                &year, &month, &day, &hour, &minute, &second) != 6) {
        return -1;
    }

    time_t now = Time.now();

    struct tm t = {0};
    t.tm_year = year - 1900;
    t.tm_mon  = month - 1;
    t.tm_mday = day;
    t.tm_hour = hour;
    t.tm_min  = minute;
    t.tm_sec  = second;

    time_t busTime = mktime(&t);
    int diff = (busTime - now) / 60;

    return diff >= 0 ? diff : 0;
}

// =======================
// Fungsi setup
// =======================
void setup() {
    Serial.begin(9600);
    waitFor(Serial.isConnected, 10000);
    Serial.println("=== Particle Photon Bus Arrival ===");

    WiFi.on();
    WiFi.connect();
    while (WiFi.connecting()) {
        Serial.print(".");
        delay(500);
    }
    Serial.println("\nWiFi connected!");
}

// =======================
// Fungsi loop
// =======================
void loop() {
    // Pastikan hanya satu metode request yang aktif
    request.hostname = "datamall2.lta.gov.sg";
    request.port = 80; // Gunakan port 80 untuk HTTP
    request.path = "/ltaodataservice/BusArrivalv2?BusStopCode=" + busStopCode;
    
    // Baris ini yang menyebabkan error, jadi kita hapus atau komentari
    // request.hostname = "192.168.100.39";
    // request.port = 3000;
    // request.path = "/bus-arrival?busStopCode=" + busStopCode;

    Serial.println("\nMengambil data dari API...");
    http.get(request, response, headers);

    if (response.status == 200) {
        // Parsing JSON
        StaticJsonDocument<4096> doc;
        DeserializationError error = deserializeJson(doc, response.body.c_str());

        if (error) {
            Serial.print("[Error] Parsing JSON gagal: ");
            Serial.println(error.c_str());
        } else {
            JsonArray services = doc["Services"].as<JsonArray>();
            for (JsonObject svc : services) {
                const char* serviceNo = svc["ServiceNo"];
                const char* nextBusStr = svc["NextBus"]["EstimatedArrival"];
                const char* nextBus2Str = svc["NextBus2"]["EstimatedArrival"];

                int minutes1 = calcMinutes(nextBusStr);
                int minutes2 = calcMinutes(nextBus2Str);

                Serial.printf("Bus %s → %d min, %d min\n", serviceNo, minutes1, minutes2);
            }
        }
    } else {
        Serial.println("[Error] Gagal ambil data dari API");
        Serial.printf("Status: %d\n", response.status);
        Serial.println(response.body);
    }

    delay(60000); // tunggu 1 menit sebelum ambil data lagi
}