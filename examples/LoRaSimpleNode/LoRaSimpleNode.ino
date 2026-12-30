/*
 * SPDX-FileCopyrightText: 2024 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

/*
  LoRa Simple Gateway/Node Exemple

  This code uses InvertIQ function to create a simple Gateway/Node logic.

  Gateway - Sends messages with enableInvertIQ()
          - Receives messages with disableInvertIQ()

  Node    - Sends messages with disableInvertIQ()
          - Receives messages with enableInvertIQ()

  With this arrangement a Gateway never receive messages from another Gateway
  and a Node never receive message from another Node.
  Only Gateway to Node and vice versa.

  Receive only by default. With TX enabled, the node sends every seven seconds.

  InvertIQ function basically invert the LoRa I and Q signals.

  See the Semtech datasheet, http://www.semtech.com/images/datasheet/sx1276.pdf
  for more on InvertIQ register 0x33.

  created 05 August 2018
  by Luiz H. Cassettari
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

void LoRa_rxMode();
void LoRa_txMode();
void LoRa_sendMessage(String message);
void onReceive(int packetSize);
void onTxDone();
boolean runEvery(unsigned long interval);

void setup()
{
    Serial.begin(115200);                            // initialize serial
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

    Serial.println("LoRa init succeeded.");
    Serial.println();
    Serial.println("LoRa Simple Node");
    Serial.println("Only receive messages from gateways");
    Serial.println(kEnableTx ? "Tx: invertIQ disable" : "TX disabled (receive only)");
    Serial.println("Rx: invertIQ enable");
    Serial.println();

    LoRa.onReceive(onReceive);
    LoRa.onTxDone(onTxDone);
    LoRa_rxMode();
}

void loop()
{
    // At SF12 the example packet takes over a second. Leave time to receive replies.
    if (kEnableTx && runEvery(7000)) {
        String message = "HeLoRa World! ";
        message += "I'm a Node! ";
        message += millis();

        LoRa_sendMessage(message);  // send a message

        Serial.println("Send Message!");
    }
}

void LoRa_rxMode()
{
    LoRa.enableInvertIQ();  // active invert I and Q signals
    LoRa.receive();         // set receive mode
}

void LoRa_txMode()
{
    LoRa.idle();             // set standby mode
    LoRa.disableInvertIQ();  // normal mode
}

void LoRa_sendMessage(String message)
{
    LoRa_txMode();         // set tx mode
    LoRa.beginPacket();    // start packet
    LoRa.print(message);   // add payload
    LoRa.endPacket(true);  // finish packet and send it
}

void onReceive(int packetSize)
{
    String message = "";

    while (LoRa.available()) {
        message += (char)LoRa.read();
    }

    Serial.print("Node Receive: ");
    Serial.println(message);
}

void onTxDone()
{
    Serial.println("TxDone");
    LoRa_rxMode();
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
