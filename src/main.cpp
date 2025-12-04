#include <template.h>
#include <stifler_mqtt.h>
#include <GTimer.h>
#include <Adafruit_AHTX0.h>
#include <Preferences.h>
Preferences memory;
Adafruit_AHTX0 aht;
GTimer<millis> push_message(1000, true, GTMode::Interval);
#define PIN_RELAY 4
#define PIN_RGB_RED 14
#define PIN_RGB_GREEN 13
#define PIN_RGB_BLUE 12
bool is_begin_aht = false;
bool is_wifi = false;
float threshold_max_humidity;
float threshold_min_humidity;

void relay_switch(String message){
  if (message == "on"){
    digitalWrite(PIN_RELAY, HIGH);
    public_data("relay_status", "on", true);
  }
  if (message == "off"){
    digitalWrite(PIN_RELAY, LOW);
    public_data("relay_status", "off", true);
  }
}

void switch_rgb(String color){
  if (color == "red"){
    digitalWrite(PIN_RGB_RED, LOW);
    digitalWrite(PIN_RGB_GREEN, HIGH);
    digitalWrite(PIN_RGB_BLUE, HIGH);
  }
  if (color == "blue"){
    digitalWrite(PIN_RGB_RED, HIGH);
    digitalWrite(PIN_RGB_GREEN, HIGH);
    digitalWrite(PIN_RGB_BLUE, LOW);
  }
  if (color == "green"){
    digitalWrite(PIN_RGB_RED, HIGH);
    digitalWrite(PIN_RGB_GREEN, LOW);
    digitalWrite(PIN_RGB_BLUE, HIGH);
  }
}

void set_max_humidity(String new_humidity){
  memory.begin("humidity", false);
  memory.putFloat("max_humidity", new_humidity.toFloat());
  memory.end();
  threshold_max_humidity = new_humidity.toFloat();
}

void set_min_humidity(String new_humidity){
  memory.begin("humidity", false);
  memory.putFloat("min_humidity", new_humidity.toFloat());
  memory.end();
  threshold_min_humidity = new_humidity.toFloat();
}

void setup(){  
  pinMode(PIN_RELAY, OUTPUT);
  pinMode(PIN_RGB_BLUE, OUTPUT);
  pinMode(PIN_RGB_GREEN, OUTPUT);
  pinMode(PIN_RGB_RED, OUTPUT);
  set_pin_reset(0, LOW);
  init_stif();
  arduino_ota_initial();

  add_pub_topic("connect", "stifler/home/bathroom/connect");
  add_pub_topic("relay_status", "stifler/home/bathroom/relay/status");
  add_pub_topic("status_sensor", "stifler/home/bathroom/status_sensor");
  add_pub_topic("humidity", "stifler/home/bathroom/humidity");
  add_pub_topic("temperature", "stifler/home/bathroom/temperature");

  add_sub_topic("relay_switch", "stifler/home/bathroom/relay", relay_switch);
  add_sub_topic("set_max_humidity", "stifler/home/bathroom/set_max_humidity", set_max_humidity);
  add_sub_topic("set_min_humidity", "stifler/home/bathroom/set_min_humidity", set_min_humidity);
  init_brocker();
  Wire.begin(18, 5, 100);
  aht.begin(&Wire, 0, 57);
  memory.begin("humidity", false);
  threshold_max_humidity = memory.getFloat("max_humidity", 10.0);
  threshold_min_humidity = memory.getFloat("min_humidity", 5.0);
  memory.end();
}

void loop(){
    if (loop_status_wifi()){
        loop_mqtt();
        is_wifi = true;
    }else{
      is_wifi = false;
    }
    if (push_message){
      sensors_event_t humidity, temp;
      is_begin_aht = aht.getEvent(&humidity, &temp);
      public_data("status_sensor", is_begin_aht ? "on" : "off", true);

      if (is_begin_aht){
        public_data("humidity", String(humidity.relative_humidity).c_str());
        public_data("temperature", String(temp.temperature).c_str());
        if (humidity.relative_humidity > threshold_max_humidity){
          relay_switch("on");
        }
        if (humidity.relative_humidity < threshold_min_humidity){
          relay_switch("off");
        }
      }      
    }
    if (is_wifi && is_begin_aht){
      switch_rgb("green");
    }
    if (!is_wifi){
      switch_rgb("red");
    }
    if (is_wifi && !is_begin_aht){
      switch_rgb("blue");
    }

}
