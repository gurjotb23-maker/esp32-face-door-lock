#include <Servo.h>

const int trigPin = 6;
const int echoPin = 7;
const int servoPin = 9;

int pos = 0;
long duration, distance;

Servo myservo;

void setup() {
  Serial.begin(9600);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  myservo.attach(servoPin);
  myservo.write(pos);
}

void loop() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH);
  distance = duration * 0.034 / 2;

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  if (distance < 15) {
    // Sweep servo open to 97 degrees
    for (pos = 0; pos <= 97; pos += 1) {
      myservo.write(pos);
      delay(5);
    }
    delay(10000); // Hold door open for 10 seconds
    // Sweep servo back to closed
    for (pos = 97; pos >= 0; pos -= 1) {
      myservo.write(pos);
      delay(5);
    }
  }
}
