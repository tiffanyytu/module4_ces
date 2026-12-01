# Umbrella Weather Notifier

A tangible weather notification system built with an ESP32, SG90 microservo, and the Open-Meteo weather API.

The device answers a simple question:

**Do I need to bring an umbrella today?**

Instead of displaying only a numerical forecast, the project converts precipitation probability into a physical signal. A servo rotates an umbrella-shaped horn into one of three positions:

- **NO** → umbrella upside-down
- **MAYBE** → umbrella sideways
- **YES** → umbrella upright

The built-in T-Display also shows the current temperature, precipitation probability, and recommendation.

![Demo](media/demo.gif)

## Design Goal

The project was inspired by analog weather instruments such as barometers and physical gauges.

My goal was to take information that normally exists inside a weather app and make it understandable through the movement of a physical object.

The servo-driven umbrella acts as the primary notification, while the ESP32 display provides the supporting numerical information.

## Hardware

- LILYGO / TTGO T-Display ESP32
- Miuzei MS18 9g microservo
- Custom 3D-printed umbrella servo horn
- Custom 3D-printed ESP32 / servo enclosure
- USB cable
- Jumper wires

## Servo Wiring

| Servo Wire | ESP32 |
| --- | --- |
| Brown | GND |
| Red | 5V |
| Orange / Signal | GPIO 27 |

## Software

The project uses:

- Arduino IDE
- `WiFi.h`
- `HTTPClient.h`
- `WiFiClientSecure.h`
- `Arduino_JSON.h`
- `TFT_eSPI.h`
- `ESP32Servo.h`

Weather data comes from the **Open-Meteo API**.

The device requests:

- current temperature
- today's maximum precipitation probability

## Weather Logic

The rain probability is divided into three recommendation states:

```text
0–29%   → NO UMBRELLA
30–59%  → MAYBE
60–100% → BRING UMBRELLA
```

These states map to three servo positions:

```cpp
const int ANGLE_NO = 0;
const int ANGLE_MAYBE = 90;
const int ANGLE_YES = 180;
```

The exact angles may need to be adjusted depending on how the horn is physically attached to the servo.

## Open-Meteo Request

The project requests weather data for New York City using a URL in this format:

```text
https://api.open-meteo.com/v1/forecast?latitude=40.7128&longitude=-74.0060&current=temperature_2m&daily=precipitation_probability_max&temperature_unit=fahrenheit&timezone=America%2FNew_York&forecast_days=1
```

A typical response contains values such as:

```json
{
  "current": {
    "temperature_2m": 51.0
  },
  "daily": {
    "precipitation_probability_max": [100]
  }
}
```

The ESP32 parses these values and uses the precipitation probability to determine the servo position.

## Running the Project

1. Wire the SG90 servo to the ESP32 according to the table above.
2. Open `code/umbrella_weather_notifier.ino` in Arduino IDE.
3. Replace the Wi-Fi settings with your network:

```cpp
const char* ssid = "YOUR_WIFI_NETWORK";
const char* password = "YOUR_PASSWORD";
```

4. Select:

```text
Board: ESP32 Dev Module
```

5. Select the serial port corresponding to the T-Display.
6. Upload the sketch.
7. Power the ESP32 and servo.
8. The ESP32 will:
   - connect to Wi-Fi
   - fetch weather data
   - parse temperature and precipitation probability
   - move the umbrella to the appropriate position
   - display the weather information on the screen

The left built-in button can also be used to manually refresh the weather data.

## Servo Horn

The custom horn was designed in Onshape by modifying the arrow-shaped horn created during the original servo CAD exercise.

The servo-mount geometry was preserved while the arrowhead was redesigned into a simple umbrella silhouette.

One fabrication issue was that the printed mounting hole was slightly too tight to fit onto the Miuzei MS18 servo spline. The CAD geometry matched the original horn, but the printed opening was undersized because of 3D-printing tolerances.

I carefully removed a small amount of excess material from inside the mounting hole with a file until the horn fit securely onto the servo.

## Enclosure

The enclosure holds both:

- the LILYGO T-Display
- the SG90 servo

The servo remains visible so that the umbrella can rotate freely and act as the physical notification.

## CAD Files

The `cad/` folder contains:

```text
umbrella_servo_horn.stl
enclosure.stl
onshape-links.md
```

The Onshape document links can be included in `onshape-links.md` so the original parametric models can also be viewed.

## Project Structure

```text
umbrella-weather-notifier/
├── README.md
├── code/
│   └── umbrella_weather_notifier.ino
├── cad/
│   ├── umbrella_servo_horn.stl
│   ├── enclosure.stl
│   └── onshape-links.md
└── media/
    ├── demo.gif
    ├── final-device.jpg
    ├── servo-horn.jpg
    └── enclosure.jpg
```

## Visual Documentation

### Final Device

![Final Device](media/final-device.jpg)

### Custom Servo Horn

![Umbrella Servo Horn](media/servo-horn.jpg)

### Enclosure

![Enclosure](media/enclosure.jpg)

## More Information

For more information about the artistic vision, development process, technical implementation, 3D modeling, debugging, and AI support used during the project, see the full blog post:

[Read the full project blog post](YOUR_BLOG_POST_URL)
