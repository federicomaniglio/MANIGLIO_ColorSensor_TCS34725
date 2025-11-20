#include <Arduino.h>
#include <Wire.h>
#include "Adafruit_TCS34725.h"
#include "credentials.h"
#include <WiFi.h>
#include <WebServer.h>
WebServer server(80);

// Variabili globali per i colori
uint8_t red = 0, green = 0, blue = 0;
String hexColor = "#000000";
uint16_t colorTemp = 0;
uint16_t lux = 0;

// Impostazioni sensore
uint8_t currentIntegrationTime = TCS34725_INTEGRATIONTIME_154MS;
tcs34725Gain_t currentGain = TCS34725_GAIN_4X;

// Variabili per la calibrazione del bianco
bool whiteBalanceCalibrated = false;
float whiteBalanceR = 1.0;
float whiteBalanceG = 1.0;
float whiteBalanceB = 1.0;

// Inizializza il sensore TCS34725
Adafruit_TCS34725 tcs = Adafruit_TCS34725(currentIntegrationTime, currentGain);

// Funzione per reinizializzare il sensore con nuove impostazioni
bool reinitializeSensor(uint8_t integrationTime, tcs34725Gain_t gain) {
    currentIntegrationTime = integrationTime;
    currentGain = gain;

    // Ricrea l'oggetto sensore con nuove impostazioni
    tcs = Adafruit_TCS34725(currentIntegrationTime, currentGain);

    if (tcs.begin()) {
        Serial.println("Sensore reinizializzato con successo!");
        return true;
    }
    Serial.println("Errore nella reinizializzazione del sensore!");
    return false;
}

// Funzione per convertire RGB in valori 0-255 con white balance
void normalizeRGB(uint16_t r, uint16_t g, uint16_t b, uint16_t c) {
    // Normalizza i valori rispetto al canale Clear
    if (c > 0) {
        float ratio = 255.0 / c;

        // Applica la calibrazione del bianco se disponibile
        float calibratedR = r * whiteBalanceR;
        float calibratedG = g * whiteBalanceG;
        float calibratedB = b * whiteBalanceB;

        red = constrain((int)(calibratedR * ratio), 0, 255);
        green = constrain((int)(calibratedG * ratio), 0, 255);
        blue = constrain((int)(calibratedB * ratio), 0, 255);
    }
}

// Funzione per convertire RGB in HEX
String rgbToHex(uint8_t r, uint8_t g, uint8_t b) {
    char hex[8];
    sprintf(hex, "#%02X%02X%02X", r, g, b);
    return String(hex);
}

// Funzione per calibrare il bianco
bool calibrateWhiteBalance() {
    Serial.println("Inizializzazione calibrazione bianco...");

    // Effettua più letture per avere una media più stabile
    const int numReadings = 10;
    uint32_t totalR = 0, totalG = 0, totalB = 0, totalC = 0;

    for (int i = 0; i < numReadings; i++) {
        uint16_t r, g, b, c;
        tcs.getRawData(&r, &g, &b, &c);
        totalR += r;
        totalG += g;
        totalB += b;
        totalC += c;
        delay(100);
    }

    // Calcola la media
    float avgR = totalR / (float)numReadings;
    float avgG = totalG / (float)numReadings;
    float avgB = totalB / (float)numReadings;
    float avgC = totalC / (float)numReadings;

    // Verifica che i valori siano validi
    if (avgC < 100) {
        Serial.println("Errore: Luce insufficiente per la calibrazione");
        return false;
    }

    // Trova il valore massimo tra R, G, B
    float maxValue = max(avgR, max(avgG, avgB));

    // Calcola i fattori di bilanciamento
    // Il canale con valore massimo avrà fattore 1.0
    // Gli altri avranno fattori > 1.0 per essere amplificati
    whiteBalanceR = maxValue / avgR;
    whiteBalanceG = maxValue / avgG;
    whiteBalanceB = maxValue / avgB;

    whiteBalanceCalibrated = true;

    Serial.println("Calibrazione completata!");
    Serial.print("Fattori WB - R: ");
    Serial.print(whiteBalanceR, 3);
    Serial.print(", G: ");
    Serial.print(whiteBalanceG, 3);
    Serial.print(", B: ");
    Serial.println(whiteBalanceB, 3);

    return true;
}

// Funzione per resettare la calibrazione
void resetWhiteBalance() {
    whiteBalanceCalibrated = false;
    whiteBalanceR = 1.0;
    whiteBalanceG = 1.0;
    whiteBalanceB = 1.0;
    Serial.println("Calibrazione bianco resettata");
}

// Funzione per ottenere il nome leggibile dell'integration time
String getIntegrationTimeName(uint8_t time) {
    switch(time) {
        case TCS34725_INTEGRATIONTIME_2_4MS: return "2.4ms";
        case TCS34725_INTEGRATIONTIME_24MS: return "24ms";
        case TCS34725_INTEGRATIONTIME_50MS: return "50ms";
        case TCS34725_INTEGRATIONTIME_101MS: return "101ms";
        case TCS34725_INTEGRATIONTIME_154MS: return "154ms";
        case TCS34725_INTEGRATIONTIME_614MS: return "614ms";
        default: return "Unknown";
    }
}

// Funzione per ottenere il nome leggibile del gain
String getGainName(tcs34725Gain_t gain) {
    switch(gain) {
        case TCS34725_GAIN_1X: return "1x";
        case TCS34725_GAIN_4X: return "4x";
        case TCS34725_GAIN_16X: return "16x";
        case TCS34725_GAIN_60X: return "60x";
        default: return "Unknown";
    }
}

// Pagina HTML con rettangolo colorato e aggiornamento real-time
void handleRoot() {
    String html = "<!DOCTYPE html><html><head>";
    html += "<meta charset='UTF-8'>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
    html += "<title>TCS34725 Color Sensor</title>";
    html += "<style>";
    html += "body { font-family: Arial, sans-serif; margin: 0; padding: 20px; background: #f0f0f0; }";
    html += ".container { max-width: 600px; margin: 0 auto; background: white; padding: 30px; border-radius: 10px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }";
    html += "h1 { color: #333; text-align: center; margin-bottom: 30px; }";
    html += ".color-box { width: 100%; height: 200px; border-radius: 8px; margin: 20px 0; border: 2px solid #ddd; box-shadow: 0 2px 5px rgba(0,0,0,0.1); transition: background-color 0.3s ease; }";
    html += ".info { background: #f8f9fa; padding: 15px; border-radius: 5px; margin: 10px 0; }";
    html += ".info-row { display: flex; justify-content: space-between; padding: 8px 0; border-bottom: 1px solid #e0e0e0; }";
    html += ".info-row:last-child { border-bottom: none; }";
    html += ".label { font-weight: bold; color: #555; }";
    html += ".value { color: #333; font-family: monospace; }";
    html += ".settings { background: #e8f4f8; padding: 20px; border-radius: 5px; margin: 20px 0; }";
    html += ".calibration { background: #fff3cd; padding: 20px; border-radius: 5px; margin: 20px 0; border: 2px solid #ffc107; }";
    html += ".settings h2, .calibration h2 { margin-top: 0; color: #333; font-size: 18px; }";
    html += ".setting-group { margin: 15px 0; }";
    html += ".setting-group label { display: block; margin-bottom: 5px; font-weight: bold; color: #555; }";
    html += "select { width: 100%; padding: 10px; border-radius: 5px; border: 1px solid #ccc; font-size: 14px; }";
    html += "button { background: #007bff; color: white; border: none; padding: 12px 30px; border-radius: 5px; cursor: pointer; font-size: 16px; width: 100%; margin-top: 10px; }";
    html += "button:hover { background: #0056b3; }";
    html += "button:active { transform: scale(0.98); }";
    html += ".btn-calibrate { background: #ffc107; color: #333; }";
    html += ".btn-calibrate:hover { background: #e0a800; }";
    html += ".btn-reset { background: #dc3545; }";
    html += ".btn-reset:hover { background: #c82333; }";
    html += ".status { text-align: center; padding: 10px; margin-top: 10px; border-radius: 5px; font-size: 12px; }";
    html += ".status.online { background: #d4edda; color: #155724; }";
    html += ".status.offline { background: #f8d7da; color: #721c24; }";
    html += ".wb-status { padding: 10px; margin: 10px 0; border-radius: 5px; text-align: center; font-weight: bold; }";
    html += ".wb-active { background: #d4edda; color: #155724; }";
    html += ".wb-inactive { background: #f8d7da; color: #721c24; }";
    html += ".instruction { background: #e7f3ff; padding: 15px; border-radius: 5px; margin: 10px 0; border-left: 4px solid #007bff; }";
    html += ".instruction p { margin: 5px 0; font-size: 14px; color: #333; }";
    html += "</style>";
    html += "<script>";
    html += "let updateInterval;";
    html += "async function updateData() {";
    html += "  try {";
    html += "    const response = await fetch('/json');";
    html += "    const data = await response.json();";
    html += "    document.getElementById('colorBox').style.backgroundColor = data.hex;";
    html += "    document.getElementById('hexValue').textContent = data.hex;";
    html += "    document.getElementById('rgbValue').textContent = data.rgb.r + ', ' + data.rgb.g + ', ' + data.rgb.b;";
    html += "    document.getElementById('tempValue').textContent = data.colorTemp + ' K';";
    html += "    document.getElementById('luxValue').textContent = data.lux + ' lux';";
    html += "    document.getElementById('intTimeValue').textContent = data.integrationTime;";
    html += "    document.getElementById('gainValue').textContent = data.gain;";
    html += "    const wbStatus = document.getElementById('wbStatus');";
    html += "    if(data.whiteBalanceActive) {";
    html += "      wbStatus.className = 'wb-status wb-active';";
    html += "      wbStatus.textContent = '✓ Calibrazione Bianco Attiva';";
    html += "      document.getElementById('wbFactors').textContent = 'R: ' + data.wbR + ', G: ' + data.wbG + ', B: ' + data.wbB;";
    html += "    } else {";
    html += "      wbStatus.className = 'wb-status wb-inactive';";
    html += "      wbStatus.textContent = '✗ Calibrazione Bianco Non Attiva';";
    html += "      document.getElementById('wbFactors').textContent = 'Non calibrato';";
    html += "    }";
    html += "    document.getElementById('status').className = 'status online';";
    html += "    document.getElementById('status').textContent = '● Online - Aggiornamento continuo';";
    html += "  } catch(e) {";
    html += "    document.getElementById('status').className = 'status offline';";
    html += "    document.getElementById('status').textContent = '● Offline - Errore connessione';";
    html += "  }";
    html += "}";
    html += "async function updateSettings() {";
    html += "  const intTime = document.getElementById('integrationTime').value;";
    html += "  const gain = document.getElementById('gain').value;";
    html += "  try {";
    html += "    const response = await fetch('/config?intTime=' + intTime + '&gain=' + gain);";
    html += "    const result = await response.json();";
    html += "    if(result.success) {";
    html += "      alert('Impostazioni aggiornate con successo!');";
    html += "    } else {";
    html += "      alert('Errore nell\\'aggiornamento delle impostazioni');";
    html += "    }";
    html += "  } catch(e) {";
    html += "    alert('Errore di comunicazione con il sensore');";
    html += "  }";
    html += "}";
    html += "async function calibrateWhite() {";
    html += "  if(!confirm('Posiziona il sensore su una superficie bianca e premi OK')) return;";
    html += "  try {";
    html += "    document.getElementById('wbStatus').textContent = '⏳ Calibrazione in corso...';";
    html += "    const response = await fetch('/calibrate');";
    html += "    const result = await response.json();";
    html += "    if(result.success) {";
    html += "      alert('Calibrazione completata con successo!\\nFattori WB:\\nR: ' + result.wbR + '\\nG: ' + result.wbG + '\\nB: ' + result.wbB);";
    html += "    } else {";
    html += "      alert('Errore nella calibrazione: ' + (result.error || 'Sconosciuto'));";
    html += "    }";
    html += "  } catch(e) {";
    html += "    alert('Errore di comunicazione durante la calibrazione');";
    html += "  }";
    html += "}";
    html += "async function resetWhite() {";
    html += "  if(!confirm('Sei sicuro di voler resettare la calibrazione?')) return;";
    html += "  try {";
    html += "    const response = await fetch('/reset-calibration');";
    html += "    const result = await response.json();";
    html += "    if(result.success) {";
    html += "      alert('Calibrazione resettata!');";
    html += "    }";
    html += "  } catch(e) {";
    html += "    alert('Errore durante il reset');";
    html += "  }";
    html += "}";
    html += "window.onload = function() {";
    html += "  updateData();";
    html += "  updateInterval = setInterval(updateData, 200);";
    html += "};";
    html += "</script>";
    html += "</head><body>";
    html += "<div class='container'>";
    html += "<h1>🎨 TCS34725 Color Sensor</h1>";
    html += "<div class='status online' id='status'>● Online - Aggiornamento continuo</div>";

    html += "<div class='color-box' id='colorBox' style='background-color: " + hexColor + ";'></div>";

    html += "<div class='info'>";
    html += "<div class='info-row'><span class='label'>Colore HEX:</span><span class='value' id='hexValue'>" + hexColor + "</span></div>";
    html += "<div class='info-row'><span class='label'>RGB:</span><span class='value' id='rgbValue'>" + String(red) + ", " + String(green) + ", " + String(blue) + "</span></div>";
    html += "<div class='info-row'><span class='label'>Temperatura:</span><span class='value' id='tempValue'>" + String(colorTemp) + " K</span></div>";
    html += "<div class='info-row'><span class='label'>Luminosità:</span><span class='value' id='luxValue'>" + String(lux) + " lux</span></div>";
    html += "</div>";

    html += "<div class='calibration'>";
    html += "<h2>⚖️ Calibrazione Bianco</h2>";
    html += "<div id='wbStatus' class='wb-status ";
    html += whiteBalanceCalibrated ? "wb-active'>✓ Calibrazione Bianco Attiva" : "wb-inactive'>✗ Calibrazione Bianco Non Attiva";
    html += "</div>";
    html += "<div class='info-row'><span class='label'>Fattori WB:</span><span class='value' id='wbFactors'>";
    if (whiteBalanceCalibrated) {
        html += "R: " + String(whiteBalanceR, 3) + ", G: " + String(whiteBalanceG, 3) + ", B: " + String(whiteBalanceB, 3);
    } else {
        html += "Non calibrato";
    }
    html += "</span></div>";
    html += "<div class='instruction'>";
    html += "<p><strong>📝 Istruzioni per la calibrazione:</strong></p>";
    html += "<p>1. Posiziona il sensore su una superficie bianca pura</p>";
    html += "<p>2. Assicurati che ci sia una buona illuminazione</p>";
    html += "<p>3. Clicca su 'Calibra Bianco' e attendi</p>";
    html += "</div>";
    html += "<button class='btn-calibrate' onclick='calibrateWhite()'>⚖️ Calibra Bianco</button>";
    html += "<button class='btn-reset' onclick='resetWhite()'>🔄 Reset Calibrazione</button>";
    html += "</div>";

    html += "<div class='settings'>";
    html += "<h2>⚙️ Impostazioni Sensore</h2>";
    html += "<div class='info-row'><span class='label'>Integration Time:</span><span class='value' id='intTimeValue'>" + getIntegrationTimeName(currentIntegrationTime) + "</span></div>";
    html += "<div class='info-row'><span class='label'>Gain:</span><span class='value' id='gainValue'>" + getGainName(currentGain) + "</span></div>";
    html += "<div class='setting-group'>";
    html += "<label>Integration Time:</label>";
    html += "<select id='integrationTime'>";
    html += "<option value='0'>2.4ms (veloce)</option>";
    html += "<option value='1'>24ms</option>";
    html += "<option value='2'>50ms</option>";
    html += "<option value='3'>101ms</option>";
    html += "<option value='4' selected>154ms (default)</option>";
    html += "<option value='5'>700ms (preciso)</option>";
    html += "</select>";
    html += "</div>";
    html += "<div class='setting-group'>";
    html += "<label>Gain:</label>";
    html += "<select id='gain'>";
    html += "<option value='0'>1x (molto luminoso)</option>";
    html += "<option value='1' selected>4x (default)</option>";
    html += "<option value='2'>16x</option>";
    html += "<option value='3'>60x (buio)</option>";
    html += "</select>";
    html += "</div>";
    html += "<button onclick='updateSettings()'>💾 Applica Impostazioni</button>";
    html += "</div>";

    html += "</div>";
    html += "</body></html>";

    server.send(200, "text/html", html);
}

// Endpoint JSON per API
void handleJSON() {
    String json = "{";
    json += "\"hex\":\"" + hexColor + "\",";
    json += "\"rgb\":{\"r\":" + String(red) + ",\"g\":" + String(green) + ",\"b\":" + String(blue) + "},";
    json += "\"colorTemp\":" + String(colorTemp) + ",";
    json += "\"lux\":" + String(lux) + ",";
    json += "\"integrationTime\":\"" + getIntegrationTimeName(currentIntegrationTime) + "\",";
    json += "\"gain\":\"" + getGainName(currentGain) + "\",";
    json += "\"whiteBalanceActive\":" + String(whiteBalanceCalibrated ? "true" : "false") + ",";
    json += "\"wbR\":\"" + String(whiteBalanceR, 3) + "\",";
    json += "\"wbG\":\"" + String(whiteBalanceG, 3) + "\",";
    json += "\"wbB\":\"" + String(whiteBalanceB, 3) + "\"";
    json += "}";

    server.send(200, "application/json", json);
}

// Endpoint per configurare il sensore
void handleConfig() {
    if (server.hasArg("intTime") && server.hasArg("gain")) {
        uint8_t intTimeIndex = server.arg("intTime").toInt();
        uint8_t gainIndex = server.arg("gain").toInt();

        // Mappa gli indici ai valori reali
        uint8_t integrationTimes[] = {
            TCS34725_INTEGRATIONTIME_2_4MS,
            TCS34725_INTEGRATIONTIME_24MS,
            TCS34725_INTEGRATIONTIME_50MS,
            TCS34725_INTEGRATIONTIME_101MS,
            TCS34725_INTEGRATIONTIME_154MS,
            TCS34725_INTEGRATIONTIME_614MS
        };

        tcs34725Gain_t gains[] = {
            TCS34725_GAIN_1X,
            TCS34725_GAIN_4X,
            TCS34725_GAIN_16X,
            TCS34725_GAIN_60X
        };

        if (intTimeIndex < 6 && gainIndex < 4) {
            bool success = reinitializeSensor(integrationTimes[intTimeIndex], gains[gainIndex]);

            String json = "{\"success\":";
            json += success ? "true" : "false";
            json += "}";

            server.send(200, "application/json", json);
            return;
        }
    }

    server.send(400, "application/json", "{\"success\":false,\"error\":\"Invalid parameters\"}");
}

// Endpoint per calibrare il bianco
void handleCalibrate() {
    bool success = calibrateWhiteBalance();

    String json = "{\"success\":";
    json += success ? "true" : "false";
    if (success) {
        json += ",\"wbR\":\"" + String(whiteBalanceR, 3) + "\"";
        json += ",\"wbG\":\"" + String(whiteBalanceG, 3) + "\"";
        json += ",\"wbB\":\"" + String(whiteBalanceB, 3) + "\"";
    } else {
        json += ",\"error\":\"Luce insufficiente o errore sensore\"";
    }
    json += "}";

    server.send(200, "application/json", json);
}

// Endpoint per resettare la calibrazione
void handleResetCalibration() {
    resetWhiteBalance();
    server.send(200, "application/json", "{\"success\":true}");
}

void setup() {
    // Inizializza comunicazione seriale
    Serial.begin(115200);
    delay(10);

    Serial.println("\n\nTCS34725 Web Server - Real Time");
    Serial.println("================================");

    // Connessione WiFi
    Serial.print("Connessione a WiFi");
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        Serial.print(".");
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nConnesso!");
        Serial.print("Indirizzo IP: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("\nErrore connessione WiFi!");
        Serial.println("Controlla le credenziali in credentials.h");
    }

    // Inizializza il sensore
    if (tcs.begin()) {
        Serial.println("Sensore TCS34725 trovato!");
        Serial.println("Integration Time: " + getIntegrationTimeName(currentIntegrationTime));
        Serial.println("Gain: " + getGainName(currentGain));
    } else {
        Serial.println("Errore: Sensore TCS34725 non trovato!");
        Serial.println("Controlla i collegamenti I2C:");
        Serial.println("- SDA -> GPIO 21 (ESP32) o GPIO 4 (ESP8266)");
        Serial.println("- SCL -> GPIO 22 (ESP32) o GPIO 5 (ESP8266)");
        Serial.println("- VIN -> 3.3V");
        Serial.println("- GND -> GND");
    }

    // Configura web server
    server.on("/", handleRoot);
    server.on("/json", handleJSON);
    server.on("/config", handleConfig);
    server.on("/calibrate", handleCalibrate);
    server.on("/reset-calibration", handleResetCalibration);
    server.begin();

    Serial.println("Web server avviato!");
    Serial.println("Apri il browser e vai a: http://" + WiFi.localIP().toString());
    Serial.println("Aggiornamento real-time ogni 200ms");
}

void loop() {
    // Gestisci richieste web
    server.handleClient();

    // Leggi dal sensore ogni 200ms per aggiornamento quasi real-time
    static unsigned long lastRead = 0;
    if (millis() - lastRead > 200) {
        lastRead = millis();

        uint16_t r, g, b, c;
        tcs.getRawData(&r, &g, &b, &c);

        // Normalizza e converti in HEX
        normalizeRGB(r, g, b, c);
        hexColor = rgbToHex(red, green, blue);

        // Calcola temperatura e luminosità
        colorTemp = tcs.calculateColorTemperature(r, g, b);
        lux = tcs.calculateLux(r, g, b);

        // Stampa i risultati sulla seriale ogni secondo
        static unsigned long lastPrint = 0;
        if (millis() - lastPrint > 1000) {
            lastPrint = millis();
            Serial.println("----------------------------");
            Serial.print("HEX: ");
            Serial.println(hexColor);
            Serial.print("RGB: ");
            Serial.print(red);
            Serial.print(", ");
            Serial.print(green);
            Serial.print(", ");
            Serial.println(blue);
            Serial.print("Temperatura: ");
            Serial.print(colorTemp);
            Serial.println(" K");
            Serial.print("Luminosità: ");
            Serial.print(lux);
            Serial.println(" lux");
            Serial.print("Settings - Int: ");
            Serial.print(getIntegrationTimeName(currentIntegrationTime));
            Serial.print(", Gain: ");
            Serial.println(getGainName(currentGain));
        }
    }
}
