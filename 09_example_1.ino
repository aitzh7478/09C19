// Arduino pin assignment
#define PIN_LED  9
#define PIN_TRIG 12
#define PIN_ECHO 13

// configurable parameters
#define SND_VEL 346.0     // sound velocity at 24 celsius degree (unit: m/sec)
#define INTERVAL 25       // sampling interval (unit: msec)
#define PULSE_DURATION 10 // ultra-sound Pulse Duration (unit: usec)
#define _DIST_MIN 100     // minimum distance to be measured (unit: mm)
#define _DIST_MAX 300     // maximum distance to be measured (unit: mm)

#define TIMEOUT ((INTERVAL / 2) * 1000.0) // maximum echo waiting time (unit: usec)
#define SCALE (0.001 * 0.5 * SND_VEL)     // coefficent to convert duration to distance

// ---- Median Filter Setup ----
#define N 10   // <<< change this to 3, 10, 30 for different tests

float samples[N];   // circular buffer
int index_sample = 0;
bool buffer_filled = false;

unsigned long last_sampling_time;   // unit: msec

void setup() {
  // initialize GPIO pins
  pinMode(PIN_LED,OUTPUT);
  pinMode(PIN_TRIG,OUTPUT);
  pinMode(PIN_ECHO,INPUT);
  digitalWrite(PIN_TRIG, LOW);

  // initialize serial port
  Serial.begin(115200);
}

void loop() {
  float dist_raw, dist_median;
  
  // wait until next sampling time
  if (millis() < last_sampling_time + INTERVAL)
    return;

  // get raw measurement
  dist_raw = USS_measure(PIN_TRIG, PIN_ECHO);

  // add new sample to buffer
  samples[index_sample] = dist_raw;
  index_sample = (index_sample + 1) % N;
  if (index_sample == 0) buffer_filled = true;

  // compute median only if buffer has enough data
  if (buffer_filled) {
    dist_median = getMedian(samples, N);
  } else {
    dist_median = dist_raw;  // not enough data yet
  }

  // ---- Serial Plotter Output ----
  Serial.print("Min:");   Serial.print(_DIST_MIN);
  Serial.print(",raw:");  Serial.print(dist_raw);
  Serial.print(",ema:");  Serial.print(dist_raw);   // EMA removed, so just echo raw
  Serial.print(",median:"); Serial.print(dist_median);
  Serial.print(",Max:");  Serial.print(_DIST_MAX);
  Serial.println("");

  // LED ON if raw is out of range
  if ((dist_raw >= _DIST_MIN) && (dist_raw <= _DIST_MAX))
  digitalWrite(PIN_LED, HIGH);   // LED ON when object in range
else
  digitalWrite(PIN_LED, LOW);    // LED OFF when out of range


  // update last sampling time
  last_sampling_time += INTERVAL;
}

// get a distance reading from USS. return value is in millimeter.
float USS_measure(int TRIG, int ECHO) {
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(PULSE_DURATION);
  digitalWrite(TRIG, LOW);
  
  return pulseIn(ECHO, HIGH, TIMEOUT) * SCALE; // unit: mm
}

// ---- Median Function ----
float getMedian(float *arr, int size) {
  float temp[size];
  for (int i = 0; i < size; i++) temp[i] = arr[i];

  // simple bubble sort
  for (int i = 0; i < size - 1; i++) {
    for (int j = i + 1; j < size; j++) {
      if (temp[i] > temp[j]) {
        float t = temp[i];
        temp[i] = temp[j];
        temp[j] = t;
      }
    }
  }

  // return median
  if (size % 2 == 0)
    return (temp[size/2 - 1] + temp[size/2]) / 2.0;
  else
    return temp[size/2];
}
