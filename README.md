# AWS IoT Gas Monitor

This repository contains an example of how to use AWS IoT to communicate with ESP32 devices. We are using Maker Feather AIoT S3 as our IoT device. The project implements a **real-time gas detection system** that activates a fan and LED when gas levels exceed a threshold, and reports sensor data to AWS IoT Core via MQTT.

**Reference:**
- [Maker Feather AIoT S3](https://wiki.cytron.io/ct-s3-aiot)
- [Getting Started with Maker Feather AIoT S3 (Arduino IDE)](https://wiki.cytron.io/ct-s3-aiot-arduino)
- [ESP32 - AWS IoT Tutorial](https://randomnerdtutorials.com/esp32-aws-iot-core/)

---

## Hardware

| Component | Pin |
|---|---|
| MQ-2 Gas Sensor (Signal) | GPIO 0 |
| Fan Relay | GPIO 1 |
| Status LED | GPIO 11 |

---

## Setting Up AWS IoT Core

Follow the steps in the [ESP32 - AWS IoT Tutorial](https://randomnerdtutorials.com/esp32-aws-iot-core/) to set up AWS IoT Core. This comprises the following steps:

1. Create a **Thing** in AWS IoT and set the **Thing name**.
2. Create a policy and generate the credentials. You should download all the files containing your certificate and the private keys:
   - `AmazonRootCA1.pem`
   - `xxxx-certificate.pem.crt`
   - `xxxx-private.pem.key`

You can open these files using a text editor. You will need to copy some of the information here to the file `secrets.h` inside the `arduino` folder in this repository.

---

## Installing Arduino Libraries

Follow the steps in the [ESP32 - AWS IoT Tutorial](https://randomnerdtutorials.com/esp32-aws-iot-core/) to install the required Arduino libraries. This comprises the following steps:

1. Open the file `gas_monitor.ino` inside the `arduino` directory.
2. Open the Library Manager in Arduino IDE.
3. Search for **MQTT** by Joel Gaehwiler. Click install.
4. Search for **ArduinoJson** by Benoit Blanchon. Click install.

---

## Editing the Credentials

Open and edit the file `secrets.h` inside the `arduino` directory in this repository. The file contains something like the following:

```cpp
#include <pgmspace.h>

#define SECRET
#define THINGNAME "Your THING name in AWS IoT"

const char WIFI_SSID[] = "Your SSID";
const char WIFI_PASSWORD[] = "Your wifi password";
const char AWS_IOT_ENDPOINT[] = "YOUR_END_POINT.amazonaws.com";

// Amazon Root CA 1
static const char AWS_CERT_CA[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
)EOF";

// Device Certificate
static const char AWS_CERT_CRT[] PROGMEM = R"KEY(
-----BEGIN CERTIFICATE-----
)KEY";

// Device Private Key
static const char AWS_CERT_PRIVATE[] PROGMEM = R"KEY(
-----BEGIN RSA PRIVATE KEY-----
)KEY";
```

You need to edit the following:

- Edit the name of your Thing under `THINGNAME`.
- Edit your WiFi SSID under `WIFI_SSID` by replacing the string `"Your SSID"`.
- Edit your WiFi password under `WIFI_PASSWORD` by replacing the string `"Your wifi password"`.
- Find your endpoint by going to AWS IoT console and select **Connect → Domain Configuration** from the left menu. Find the field under "Domain name". It should look something like `xxxx.region-name.amazonaws.com`.
- Edit the endpoint name under `AWS_IOT_ENDPOINT` by replacing the string `"YOUR_END_POINT.amazonaws.com"`.
- Open the downloaded files and copy the certificate into the fields:
  - Amazon Root CA 1
  - Device Certificate
  - Device Private Key

---

## How It Works

The firmware has two layers of logic:

**Local Logic (Instant Response)** — Runs every loop iteration with no delay. If the gas sensor reading exceeds the threshold, the fan relay and LED are switched on immediately.

**Cloud Logic (Interval Reporting)** — Every 4 seconds, the device publishes a JSON payload to AWS IoT Core containing the current gas level, threshold, fan status, and device uptime.

### MQTT Topics

| Direction | Topic |
|---|---|
| ESP32 → AWS | `esp32/gas-monitor` |
| AWS → ESP32 | `esp32/aws-to-esp32` |

### Published Payload Example

```json
{
  "gas_level": 1500,
  "threshold": 2000,
  "fan_status": "OFF",
  "uptime_ms": 12043
}
```

---

## Test Sending Data From ESP32

1. Make sure your WiFi hotspot is on with the correct SSID and password as the one you set inside `secrets.h`.
2. Compile and upload the file `gas_monitor.ino`. You will see something like the following in the Serial Monitor:

```
--- System Initializing ---
Connecting to Wi-Fi
...
Wi-Fi Connected!
Connecting to AWS IoT...
AWS IoT Connected!
Cloud Update Sent: {"gas_level":1500,"threshold":2000,"fan_status":"OFF","uptime_ms":4012}
```

You can check if you receive any data from the AWS console. Refer to the tutorial in [ESP32 - AWS IoT Tutorial](https://randomnerdtutorials.com/esp32-aws-iot-core/).

1. Go to AWS IoT Core console.
2. From the left menu find **Test → MQTT test client**.
3. Under "Subscribe a topic" tab, type the following string into the "Topic filter": `esp32/gas-monitor`.
4. Click **Subscribe** button.

You should be able to see the data coming in.

---

## Updating the Threshold Remotely

You can update the gas detection threshold from AWS by publishing a JSON message to the subscribe topic `esp32/aws-to-esp32`.

### Example Payload

```json
{
  "set_threshold": 1800
}
```

The device will acknowledge the update in the Serial Monitor:

```
Incoming from AWS: [esp32/aws-to-esp32] {"set_threshold":1800}
Threshold updated to: 1800
```
