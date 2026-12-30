/*
 * SPDX-FileCopyrightText: 2024 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include <SPI.h>
#include "M5_SX127X.h"

// Module Connect Pins Config
#define CS_PIN  5
#define RST_PIN 13
#define IRQ_PIN 34

#define LORA_MISO 19
#define LORA_MOSI 23
#define LORA_SCLK 18

// Match the frequency to your module.
// #define LORA_FREQ 433E6  // M005 / M005-V11
#define LORA_FREQ     868E6  // M029 / M029-V11
#define LORA_SF       12
#define LORA_BW       125E3
#define LORA_TX_POWER 17  // dBm

// Check local channel, antenna, power and airtime limits before enabling TX.
// This sketch does not enforce a duty cycle or perform listen-before-talk.
constexpr bool kEnableTx = false;

int counter = 0;

void onTxDone();
boolean runEvery(unsigned long interval);

void setup()
{
    Serial.begin(115200);

    Serial.println("LoRa Sender non-blocking Callback");
    if (!kEnableTx) {
        Serial.println("TX disabled. Check local limits before setting kEnableTx to true.");
        return;
    }

    SPI.begin(LORA_SCLK, LORA_MISO, LORA_MOSI, -1);  // SCK, MISO, MOSI, SS
    LoRa.setSPI(&SPI);
    LoRa.setPins(CS_PIN, RST_PIN, IRQ_PIN);  // set CS, reset, IRQ pin
    while (!LoRa.begin(LORA_FREQ)) {
        Serial.println("LoRa init fail.");
        delay(1000);
    }

    LoRa.setTxPower(LORA_TX_POWER);
    LoRa.setSignalBandwidth(LORA_BW);
    LoRa.setSpreadingFactor(LORA_SF);

    LoRa.onTxDone(onTxDone);
}

void loop()
{
    if (!kEnableTx) {
        delay(1000);
        return;
    }

    if (runEvery(5000)) {  // repeat every 5000 millis

        Serial.print("Sending packet non-blocking: ");
        Serial.println(counter);

        // send in async / non-blocking mode
        LoRa.beginPacket();
        LoRa.print("hello ");
        LoRa.print(counter);
        LoRa.endPacket(true);  // true = async / non-blocking mode

        counter++;
    }
}

void onTxDone()
{
    Serial.println("TxDone");
}

boolean runEvery(unsigned long interval)
{
    static unsigned long previousMillis = 0;
    unsigned long currentMillis         = millis();
    if (currentMillis - previousMillis >= interval) {
        previousMillis = currentMillis;
        return true;
    }
    return false;
}
