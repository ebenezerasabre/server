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
