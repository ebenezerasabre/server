# IoT Home Automation System

Real-time home monitoring and control with an **ESP32**, **MQTT** and a **Raspberry Pi 3**. The ESP32 publishes temperature, pressure, air-quality and light readings every 5 seconds; a Node.js server on the Pi stores them in **PostgreSQL**, pushes them live to a web dashboard over **Socket.IO**, and sends commands back to the ESP32 to switch its outputs and a servo.

```mermaid
flowchart LR
    ESP[ESP32<br/>firmware/esp32_client] -- "home/sensors/data<br/>temp,pressure,air,light" --> MQ[(Mosquitto<br/>MQTT broker)]
    MQ --> SRV[Node.js server<br/>Express + Socket.IO]
    SRV -- "esp/cmd<br/>name,state" --> MQ
    MQ --> ESP
    SRV <--> DB[(PostgreSQL<br/>sensor_data)]
    SRV <-- "live data, commands,<br/>time-range queries" --> WEB[Web dashboard<br/>/graph, /detail]
    subgraph Raspberry Pi 3
        MQ
        SRV
        DB
    end
```

## Features

- **Live dashboard:** new readings appear every 5 seconds over Socket.IO, without reloading the page.
- **Two-way control:** checkboxes on the dashboard publish to `esp/cmd`; the ESP32 switches the matching output pin, or moves the servo for the air-quality channel.
- **History:** every 5 readings are averaged and stored, and the dashboard can query any time range ("from 24 h ago to 2 h ago").
- **REST API** for the stored data.

> **Note:** in this version the ESP32 generates the four readings itself (random values in realistic ranges) so the whole pipeline can be exercised without sensors attached; the measured values slot into the same `home/sensors/data` message.

## MQTT topics

| Topic | Direction | Payload | Example |
|---|---|---|---|
| `home/sensors/data` | ESP32 → server | `temperature,pressure,airQuality,light` | `23.41,1012.50,87.20,64.03` |
| `esp/cmd` | server → ESP32 | `name,state` (`temperature`, `pressure`, `air`, `light`; `0` or `1`) | `light,1` |

## ESP32 pins

| Pin | Use |
|---|---|
| GPIO 32 | temperature channel output |
| GPIO 33 | pressure channel output |
| GPIO 12 | air-quality channel output (set up but unused: the `air` command moves the servo) |
| GPIO 14 | light channel output |
| GPIO 13 | servo (driven by the `air` command: 0° or 180°) |

## HTTP endpoints

| Method | Path | What it does |
|---|---|---|
| GET | `/graph` | Live dashboard with the output/servo controls |
| GET | `/detail` | Stored readings and time-range search |
| GET | `/api/sensor` | Stored readings (first 5) |
| GET | `/api/sensor/:id` | One reading |
| POST | `/api/sensor` | Store a reading |
| POST | `/api/sensor/search` | Readings within a time range (`{ "timeStart": 0, "timeEnd": 24 }`, hours ago) |
| DELETE | `/api/sensor/:id` | Delete a reading |

## Project structure

```
├── index.js                     server: Express, MQTT client, Socket.IO
├── src/
│   ├── routes/                  REST routes (/api/sensor)
│   ├── controllers/             request handlers
│   ├── services/
│   ├── models/                  PostgreSQL queries (sensor_data table)
│   └── config/db.config.js      database settings, read from the environment
├── public/                      dashboard pages (graph.html, detail.ejs)
├── firmware/esp32_client/       ESP32 Arduino sketch + secrets.example.h
└── docs/SETUP.md                installing Mosquitto and PostgreSQL
```

## Running it

Install Mosquitto and PostgreSQL on the Pi first ([docs/SETUP.md](docs/SETUP.md)), then:

```bash
npm install
cp .env.example .env      # set MQTT_URL and the PostgreSQL password
npm start                 # http://<pi-address>:3000/graph
```

For the ESP32: copy `firmware/esp32_client/secrets.example.h` to `secrets.h`, fill in your Wi-Fi details and the Pi's IP address, and upload `esp32_client.ino` from the Arduino IDE (libraries: PubSubClient, ESP32Servo).

## Tech

ESP32 (Arduino) · MQTT (Mosquitto, PubSubClient, mqtt.js) · Node.js · Express · Socket.IO · PostgreSQL (`pg`) · EJS · Raspberry Pi 3

---

Built by [Ebenezer Asabre](https://ebenezerasabre.github.io).
