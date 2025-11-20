#include <Arduino.h>
#include <Wire.h>
#include "Adafruit_TCS34725.h"

// Inizializza il sensore TCS34725
// Parametri: integration time, gain
// TCS34725_INTEGRATIONTIME_2_4MS (tempo di integrazione più veloce)
// TCS34725_GAIN_1X (guadagno minimo)
Adafruit_TCS34725 tcs = Adafruit_TCS34725(TCS34725_INTEGRATIONTIME_154MS, TCS34725_GAIN_4X);

void setup() {
  // Inizializza comunicazione seriale
  Serial.begin(115200);
  while (!Serial) {
    delay(10);
  }

  Serial.println("Test sensore TCS34725");

  // Inizializza il sensore
  if (tcs.begin()) {
    Serial.println("Sensore TCS34725 trovato!");
  } else {
    Serial.println("Errore: Sensore TCS34725 non trovato!");
    Serial.println("Controlla i collegamenti I2C:");
    Serial.println("- SDA -> pin SDA");
    Serial.println("- SCL -> pin SCL");
    Serial.println("- VIN -> 3.3V o 5V");
    Serial.println("- GND -> GND");
    while (1) delay(10); // Loop infinito
  }
}

void loop() {
  uint16_t r, g, b, c;

  // Leggi i valori RGB e Clear (luminosità)
  tcs.getRawData(&r, &g, &b, &c);

  // Calcola la temperatura di colore in Kelvin
  uint16_t colorTemp = tcs.calculateColorTemperature(r, g, b);

  // Calcola il lux (luminosità)
  uint16_t lux = tcs.calculateLux(r, g, b);

  // Stampa i risultati
  Serial.println("----------------------------");
  Serial.print("Temperatura colore: "); Serial.print(colorTemp); Serial.println(" K");
  Serial.print("Luminosità: "); Serial.print(lux); Serial.println(" lux");
  Serial.print("R: "); Serial.print(r);
  Serial.print(" G: "); Serial.print(g);
  Serial.print(" B: "); Serial.print(b);
  Serial.print(" C: "); Serial.println(c);

  delay(1000); // Attendi 1 secondo tra le letture
}