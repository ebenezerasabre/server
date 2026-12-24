# Setup notes

How to install the broker and the database the server needs. The Raspberry Pi steps use Linux (Raspberry Pi OS); the macOS steps use Homebrew.

## Mosquitto (MQTT broker)

### Linux / Raspberry Pi

```bash
sudo apt-get update
sudo apt-get install mosquitto mosquitto-clients
```

Edit `/etc/mosquitto/mosquitto.conf` and add:

```conf
# Listen on all network interfaces on port 1883
listener 1883 0.0.0.0
allow_anonymous true
```

> `allow_anonymous true` is fine on a home network for a prototype. Anywhere else, add a password file (`mosquitto_passwd`) and set `allow_anonymous false`.

```bash
sudo systemctl restart mosquitto
sudo systemctl enable mosquitto     # start on boot
```

### macOS (Homebrew)

```bash
brew update
brew install mosquitto
```

Add the same two lines to `/usr/local/etc/mosquitto/mosquitto.conf` (`/opt/homebrew/etc/mosquitto/mosquitto.conf` on Apple silicon), then:

```bash
brew services restart mosquitto     # also starts it on boot
```

## PostgreSQL

### Linux / Raspberry Pi

```bash
sudo apt-get install postgresql postgresql-contrib
sudo systemctl start postgresql
sudo systemctl enable postgresql    # start on boot
```

Open the database shell as the default `postgres` superuser and create the database:

```bash
sudo -u postgres psql
```

```sql
CREATE DATABASE home;
ALTER USER postgres PASSWORD 'choose-a-password';   -- the PGPASSWORD you put in .env
```

### macOS (Homebrew)

```bash
brew update
brew install postgresql
brew services start postgresql      # also starts it on boot
createdb home
```

The `sensor_data` table is created automatically the first time the server starts.

## ESP32 wiring

| Sensor | Measures | Connection |
|---|---|---|
| BMP280 module | temperature (°C), pressure (hPa) | I2C: SDA → GPIO 21, SCL → GPIO 22, VCC → 3.3 V. Address 0x76 or 0x77 (the sketch tries both) |
| MQ-135 module | air quality (ppm, CO2-equivalent) | VCC → 5 V (the heater needs it). AO → 10 kΩ → **GPIO 34**, with 20 kΩ from GPIO 34 to GND, so 5 V at AO becomes 3.3 V at the pin |
| LDR (GL5528) | light (lux, approximate) | 3.3 V → LDR → **GPIO 35** → 10 kΩ → GND |

GPIO 34 and 35 are ADC1 pins; ADC2 pins can't be read while Wi-Fi is on. The outputs on GPIO 32, 33, 12, 14 and the servo on GPIO 13 are listed in the README.

### Calibrating the MQ-135

The sensor needs a 24–48 hour burn-in the first time, and a few minutes of warm-up after each power-on. To calibrate:

1. Leave it running in fresh outdoor air (about 400 ppm CO2) for 20 minutes.
2. Work out the sensor resistance Rs = RL × (5 V − Vout) / Vout, where Vout = the pin voltage × 1.5 (the sketch prints nothing extra; measure the pin with a multimeter).
3. Set `MQ135_R0_KOHM` in the sketch to Rs × 1.56 and upload again. With that R0 the sketch's curve, ppm = 116.6 × (Rs/R0)^−2.769, reads about 400 ppm in fresh air.

The ppm figure is an estimate from the datasheet curve; it tracks changes in air quality well, but it is not a calibrated CO2 meter.

## Node.js server

```bash
npm install
cp .env.example .env                # then edit .env
npm start
```

## ESP32 firmware

1. In the Arduino IDE, install the ESP32 board package and the **PubSubClient** and **ESP32Servo** libraries.
2. Copy `firmware/esp32_client/secrets.example.h` to `secrets.h` in the same folder and fill in your Wi-Fi details and the Pi's IP address.
3. Open `firmware/esp32_client/esp32_client.ino` and upload it.
