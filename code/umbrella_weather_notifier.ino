/**************************************************************************
  MODULE 4: Tangible Umbrella Notification System

  Hardware:
    - LILYGO / TTGO T-Display ESP32
    - SG90 servo
        Brown  -> GND
        Red    -> 5V
        Orange -> GPIO 27

  Function:
    Fetches NYC weather from Open-Meteo.

    Rain probability:
      0–29%   -> NO umbrella
      30–59%  -> MAYBE
      60–100% -> YES / bring umbrella

    Servo:
      NO    -> umbrella upside-down
      MAYBE -> umbrella sideways
      YES   -> umbrella upright

  Left T-Display button:
      manually refresh weather
**************************************************************************/

#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include <TFT_eSPI.h>
#include <ESP32Servo.h>

// keep Arduino_JSON LAST
#include <Arduino_JSON.h>


// ============================================================
// WIFI
// ============================================================

const char* ssid = "Columbia University";   //depends on WiFi network!
const char* password = "";


// ============================================================
// WEATHER LOCATION
// ============================================================

// New York City
const float LATITUDE = 40.7128;
const float LONGITUDE = -74.0060;


// ============================================================
// SERVO
// ============================================================

const int SERVO_PIN = 27;

Servo umbrellaServo;


// ------------------------------------------------------------
// SERVO POSITIONS
//
// IMPORTANT:
// Adjust these after your physical calibration.
//
// Start with these:
// ------------------------------------------------------------

const int ANGLE_NO = 0;
const int ANGLE_MAYBE = 90;
const int ANGLE_YES = 180;


// ============================================================
// RAIN THRESHOLDS
// ============================================================

// 0–29 = NO
// 30–59 = MAYBE
// 60+ = YES

const int MAYBE_THRESHOLD = 30;
const int YES_THRESHOLD = 60;


// ============================================================
// DISPLAY
// ============================================================

TFT_eSPI tft = TFT_eSPI();


// ============================================================
// BUTTON
// ============================================================

// Left built-in T-Display button
const int REFRESH_BUTTON = 0;

bool lastButtonState = HIGH;


// ============================================================
// REFRESH TIMING
// ============================================================

// Automatically refresh every 10 minutes.

const unsigned long REFRESH_INTERVAL =
  10UL * 60UL * 1000UL;

unsigned long lastWeatherUpdate = 0;


// ============================================================
// CURRENT WEATHER VALUES
// ============================================================

float currentTemperature = 0;

int rainProbability = 0;


// ============================================================
// RECOMMENDATION
// ============================================================

enum UmbrellaState {
  NO_UMBRELLA,
  MAYBE_UMBRELLA,
  YES_UMBRELLA
};

UmbrellaState currentState;


// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(115200);


  // ----------------------------------------------------------
  // DISPLAY
  // ----------------------------------------------------------

  tft.init();

  tft.setRotation(1);

  tft.fillScreen(TFT_BLACK);


  // ----------------------------------------------------------
  // SERVO
  // ----------------------------------------------------------

  umbrellaServo.attach(SERVO_PIN);

  // Begin in neutral / MAYBE position.
  umbrellaServo.write(ANGLE_MAYBE);


  // ----------------------------------------------------------
  // BUTTON
  // ----------------------------------------------------------

  pinMode(
    REFRESH_BUTTON,
    INPUT_PULLUP
  );


  // ----------------------------------------------------------
  // STARTUP SCREEN
  // ----------------------------------------------------------

  drawMessage(
    "Umbrella?",
    "Connecting WiFi..."
  );


  // ----------------------------------------------------------
  // WIFI
  // ----------------------------------------------------------

  connectToWiFi();


  // ----------------------------------------------------------
  // GET FIRST WEATHER READING
  // ----------------------------------------------------------

  fetchWeather();
}


// ============================================================
// CONNECT TO WIFI
// ============================================================

void connectToWiFi() {

  Serial.println();

  Serial.print("Connecting to ");
  Serial.println(ssid);


  WiFi.begin(
    ssid,
    password
  );


  int attempts = 0;


  while (
    WiFi.status() != WL_CONNECTED
    &&
    attempts < 30
  ) {

    delay(500);

    Serial.print(".");

    attempts++;
  }


  Serial.println();


  if (
    WiFi.status() == WL_CONNECTED
  ) {

    Serial.println(
      "WiFi connected!"
    );

    Serial.print(
      "IP address: "
    );

    Serial.println(
      WiFi.localIP()
    );


  } else {

    Serial.println(
      "WiFi connection failed."
    );


    drawMessage(
      "WiFi Error",
      "Check connection"
    );
  }
}


// ============================================================
// FETCH WEATHER
// ============================================================

void fetchWeather() {

  // ----------------------------------------------------------
  // MAKE SURE WIFI IS CONNECTED
  // ----------------------------------------------------------

  if (
    WiFi.status()
    != WL_CONNECTED
  ) {

    Serial.println(
      "WiFi disconnected. Reconnecting..."
    );

    connectToWiFi();


    if (
      WiFi.status()
      != WL_CONNECTED
    ) {

      return;
    }
  }


  drawMessage(
    "Umbrella?",
    "Updating weather..."
  );


  // ----------------------------------------------------------
  // BUILD OPEN-METEO URL
  // ----------------------------------------------------------

  String url =
    "https://api.open-meteo.com/v1/forecast"
    "?latitude=40.7128"
    "&longitude=-74.0060"
    "&current=temperature_2m"
    "&daily=precipitation_probability_max"
    "&temperature_unit=fahrenheit"
    "&timezone=America%2FNew_York"
    "&forecast_days=1";


  Serial.println();

  Serial.println(
    "Requesting weather:"
  );

  Serial.println(url);


  // ----------------------------------------------------------
  // HTTPS
  // ----------------------------------------------------------

  WiFiClientSecure client;

  // Fine for this classroom prototype.
  client.setInsecure();


  HTTPClient http;


  http.begin(
    client,
    url
  );


  // ----------------------------------------------------------
  // SEND GET REQUEST
  // ----------------------------------------------------------

  int responseCode =
    http.GET();


  Serial.print(
    "HTTP response: "
  );

  Serial.println(
    responseCode
  );


  // ----------------------------------------------------------
  // SUCCESS
  // ----------------------------------------------------------

  if (
    responseCode > 0
  ) {

    String response =
      http.getString();


    Serial.println();

    Serial.println(
      "Raw weather JSON:"
    );

    Serial.println(
      response
    );


    // --------------------------------------------------------
    // PARSE JSON
    // --------------------------------------------------------

    JSONVar weather =
      JSON.parse(response);


    if (
      JSON.typeof(weather)
      == "undefined"
    ) {

      Serial.println(
        "JSON parsing failed!"
      );


      drawMessage(
        "API Error",
        "JSON parse failed"
      );


      http.end();

      return;
    }


    // --------------------------------------------------------
    // CURRENT TEMPERATURE
    // --------------------------------------------------------

    currentTemperature =
      (double)
      weather["current"]
             ["temperature_2m"];


    // --------------------------------------------------------
    // TODAY'S MAXIMUM PRECIPITATION PROBABILITY
    //
    // Daily values are arrays because an API request could
    // normally contain multiple days.
    //
    // Since forecast_days=1, index [0] = today.
    // --------------------------------------------------------

    rainProbability =
      (int)
      (double)
      weather["daily"]
             ["precipitation_probability_max"]
             [0];


    Serial.print(
      "Temperature: "
    );

    Serial.println(
      currentTemperature
    );


    Serial.print(
      "Rain probability: "
    );

    Serial.print(
      rainProbability
    );

    Serial.println("%");


    // --------------------------------------------------------
    // DECIDE WHETHER TO BRING UMBRELLA
    // --------------------------------------------------------

    updateRecommendation();


    // --------------------------------------------------------
    // MOVE PHYSICAL UMBRELLA
    // --------------------------------------------------------

    moveUmbrella();


    // --------------------------------------------------------
    // UPDATE T-DISPLAY
    // --------------------------------------------------------

    drawWeatherScreen();


    lastWeatherUpdate =
      millis();
  }


  // ----------------------------------------------------------
  // FAILURE
  // ----------------------------------------------------------

  else {

    Serial.println(
      "Weather request failed."
    );


    drawMessage(
      "API Error",
      "Request failed"
    );
  }


  http.end();
}


// ============================================================
// DETERMINE RECOMMENDATION
// ============================================================

void updateRecommendation() {

  if (
    rainProbability
    >= YES_THRESHOLD
  ) {

    currentState =
      YES_UMBRELLA;
  }

  else if (
    rainProbability
    >= MAYBE_THRESHOLD
  ) {

    currentState =
      MAYBE_UMBRELLA;
  }

  else {

    currentState =
      NO_UMBRELLA;
  }
}


// ============================================================
// MOVE SERVO
// ============================================================

void moveUmbrella() {

  int targetAngle;


  if (
    currentState
    == YES_UMBRELLA
  ) {

    targetAngle =
      ANGLE_YES;

  }

  else if (
    currentState
    == MAYBE_UMBRELLA
  ) {

    targetAngle =
      ANGLE_MAYBE;

  }

  else {

    targetAngle =
      ANGLE_NO;
  }


  Serial.print(
    "Moving umbrella to: "
  );

  Serial.println(
    targetAngle
  );


  // ----------------------------------------------------------
  // MOVE GRADUALLY
  //
  // A slower movement looks more intentional than instantly
  // snapping from one position to another.
  // ----------------------------------------------------------

  int startAngle =
    umbrellaServo.read();


  if (
    startAngle < targetAngle
  ) {

    for (
      int angle = startAngle;
      angle <= targetAngle;
      angle++
    ) {

      umbrellaServo.write(angle);

      delay(10);
    }

  } else {

    for (
      int angle = startAngle;
      angle >= targetAngle;
      angle--
    ) {

      umbrellaServo.write(angle);

      delay(10);
    }
  }
}


// ============================================================
// DRAW WEATHER SCREEN
// ============================================================

void drawWeatherScreen() {

  tft.fillScreen(
    TFT_BLACK
  );


  // ----------------------------------------------------------
  // HEADER
  // ----------------------------------------------------------

  tft.setTextColor(
    TFT_CYAN,
    TFT_BLACK
  );


  tft.drawString(
    "NYC UMBRELLA?",
    8,
    6,
    2
  );


  // ----------------------------------------------------------
  // TEMPERATURE
  // ----------------------------------------------------------

  tft.setTextColor(
    TFT_WHITE,
    TFT_BLACK
  );


  String tempText =
    "TEMP: "
    + String(
        currentTemperature,
        0
      )
    + " F";


  tft.drawString(
    tempText,
    8,
    35,
    2
  );


  // ----------------------------------------------------------
  // RAIN PROBABILITY
  // ----------------------------------------------------------

  String rainText =
    "RAIN: "
    + String(
        rainProbability
      )
    + "%";


  tft.drawString(
    rainText,
    8,
    60,
    2
  );


  // ----------------------------------------------------------
  // RECOMMENDATION
  // ----------------------------------------------------------

  String recommendation;


  uint16_t recommendationColor;


  if (
    currentState
    == YES_UMBRELLA
  ) {

    recommendation =
      "BRING UMBRELLA";

    recommendationColor =
      TFT_RED;
  }

  else if (
    currentState
    == MAYBE_UMBRELLA
  ) {

    recommendation =
      "MAYBE";

    recommendationColor =
      TFT_YELLOW;
  }

  else {

    recommendation =
      "NO UMBRELLA";

    recommendationColor =
      TFT_GREEN;
  }


  tft.setTextColor(
    recommendationColor,
    TFT_BLACK
  );


  tft.drawString(
    recommendation,
    8,
    88,
    2
  );


  // ----------------------------------------------------------
  // REFRESH INSTRUCTION
  // ----------------------------------------------------------

  tft.setTextColor(
    TFT_DARKGREY,
    TFT_BLACK
  );


  tft.drawString(
    "Left button = refresh",
    8,
    119,
    1
  );
}


// ============================================================
// SIMPLE MESSAGE SCREEN
// ============================================================

void drawMessage(
  String title,
  String message
) {

  tft.fillScreen(
    TFT_BLACK
  );


  tft.setTextColor(
    TFT_CYAN,
    TFT_BLACK
  );


  tft.drawString(
    title,
    10,
    30,
    2
  );


  tft.setTextColor(
    TFT_WHITE,
    TFT_BLACK
  );


  tft.drawString(
    message,
    10,
    65,
    2
  );
}


// ============================================================
// LOOP
// ============================================================

void loop() {

  // ----------------------------------------------------------
  // MANUAL REFRESH BUTTON
  // ----------------------------------------------------------

  bool currentButtonState =
    digitalRead(
      REFRESH_BUTTON
    );


  if (
    lastButtonState == HIGH
    &&
    currentButtonState == LOW
  ) {

    Serial.println(
      "Manual refresh requested."
    );


    fetchWeather();


    delay(250);
  }


  lastButtonState =
    currentButtonState;


  // ----------------------------------------------------------
  // AUTOMATIC REFRESH
  // ----------------------------------------------------------

  if (
    millis()
    - lastWeatherUpdate
    >= REFRESH_INTERVAL
  ) {

    fetchWeather();
  }


  delay(20);
}
