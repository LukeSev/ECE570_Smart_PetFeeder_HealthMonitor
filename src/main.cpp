#include <Arduino.h>
#include <CatDetector.cpp>
#include <Scale.cpp>
#include <OLED.cpp>
#include <Switches.cpp>
#include <Database.cpp>

/*

Pins used:
OLED: 
  - D1/GPIO5 (SDA)
  - D2/GPIO4 (SCL)

Cat Detector/Prox Sensor:
  - D5/GPIO14 (Trigger Pin)
  - D6/GPIO12 (Echo Pin)

Scale:
  - D7/GPIO13 (DOUT)
  - D8/GPIO15 (SCK)

Switches:
  - D3/GPIO0 (Power)
  - D4/GPIO2 (Refill)

LED:
  - GPIO3 (Empty Bowl Warning)

*/

#define CALIBRATION_MODE 0

const int LED_PIN = 3;
bool LED_ON = false;

int POWER_ON = 0;

// Function Declarations
bool checkPower();
bool checkRefeed();
void handleCurrentState(unsigned long now);

// Set states for state machine
enum State {
  WAITING,
  FEEDING
};

// Set constants for state machine
const unsigned long POLLING_PERIOD = 250;     // 250 milliseconds
const unsigned long FEEDING_TIMEOUT = 10000;  // 10 seconds

// Set initial values for state machine
State state = WAITING;
unsigned long lastPoll = 0;
unsigned long feedStartTime = 0;
unsigned long timeoutStartTime = 0;



void setup() {
  Serial.begin(9600);
  // If CALIBRATION_MODE set, calibrate scale
  if(CALIBRATION_MODE) {
    calibrateScale(); // Will never exit
  }

  // Setup all our peripherals
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  setupScale();
  setupProximitySensor();
  setupOLED();
  setupSwitches();
  // wifiConnect();

}

void loop() {
  unsigned long now = millis();

  // Check if system should be on or off more often than the polling period
  if(now - lastPoll < POLLING_PERIOD) {
    // Check if power or refill button is pressed
    checkPower();
    checkRefeed();
    return; 
  } 
  lastPoll = now;

  if(!POWER_ON) {
    return;
  }

  previousFoodWeight = currentFoodWeight;
  currentFoodWeight = readWeight();
  Serial.print("Current Food Weight: ");
  Serial.print(currentFoodWeight);
  Serial.println(" grams");

  handleCurrentState(now);

  // For testing purposes (without deleting/commenting everything), end here
  return;

  // Check if refill button is pressed
  int refillBtnState = readButtonState(refillBtnPin);
  if(refillBtnState == LOW && prevRefillBtnState == HIGH) {
    Serial.println("Refill button pressed, recording event and adjusting scale...");
    refillScaleAdjustment();
    displayRecentOp(EVENT_REFILL);
    // sendData(-1, currentFoodWeight, CODE_ATE);
  } 
  prevRefillBtnState = refillBtnState;

  if(POWER_ON) {
    // Serial.println("Power Button State: ");
    // Serial.println(powerBtnState);
    // Serial.println("Refill Button State: ");
    // Serial.println(refillBtnState);
    // displayFloat(dist);
    float weight = readWeight();
    Serial.print("Weight: ");
    Serial.print(weight);
    Serial.println(" grams");
    LED_ON = weight < refillWarningWeight ? true : false;
    digitalWrite(LED_PIN, LED_ON ? HIGH : LOW);
    if(weight < refillWarningWeight) {
      displayRecentOp(EVENT_LOW);
    }
    if(detectCat()) {
      Serial.println("Cat detected! Starting feeding session...");
    }
     
    delay(100);
  }

  delay(125);
}

bool checkPower() {
  int powerBtnState = readButtonState(powerBtnPin);
    if(powerBtnState == LOW && prevPowerBtnState == HIGH) {
      POWER_ON = !POWER_ON;
      Serial.print("Power state changed to: ");
      Serial.println(POWER_ON ? "ON" : "OFF");
    } 
    prevPowerBtnState = powerBtnState;
    return POWER_ON;
}

bool checkRefeed() {
  // Check if refill button is pressed
  int refillBtnState = readButtonState(refillBtnPin);
  if(refillBtnState == LOW && prevRefillBtnState == HIGH) {
    Serial.println("Refill button pressed, recording event and adjusting scale...");
    refillScaleAdjustment();
    displayRecentOp(EVENT_REFILL);
    // sendData(-1, currentFoodWeight, CODE_ATE);
    return true;
  } 
  prevRefillBtnState = refillBtnState;
  return false;
}

void handleCurrentState(unsigned long now) {
  switch(state) {
    case WAITING:
      Serial.println("Waiting for cat...");
      if(detectCat()) {
        Serial.println("Cat detected! Starting feeding session...");
        // Check if refill button is pressed
        if(!checkRefeed()) {
          // Start feeding session
          feedStartTime = now;
          timeoutStartTime = now;
          startingFoodWeight = currentFoodWeight;
          state = FEEDING;
          Serial.println("Feeding session started...");
        }
      }
    break;
    case FEEDING:
    Serial.println("Feeding session in progress...");
      if(checkRefeed()) {
        // Done if refill occurs
        state = WAITING;
      } else {
        if(currentFoodWeight < previousFoodWeight) {
          timeoutStartTime = now; // Reset timeout if food is being eaten
        } else {
          if(now - timeoutStartTime >= FEEDING_TIMEOUT) {
            // Timeout reached, see if you need to register feeding session
            if(startingFoodWeight > currentFoodWeight) {
              // Register feeding session
              float ATE_g = startingFoodWeight - currentFoodWeight;
              int duration_s = (int)((now - feedStartTime) / 1000);
              int code = 1;
              // sendData(ATE_g, duration_s, code);
              displayFeedingResults(ATE_g);
              Serial.println("Feeding session complete! Data sent to database.");
            } 
            state = WAITING; // Go back to waiting state
          }
        }
      }
    break;
  }
}