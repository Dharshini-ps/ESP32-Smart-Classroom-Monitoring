ESP32 Smart Classroom Monitoring and Automation System

Project Overview

The ESP32 Smart Classroom Monitoring and Automation System is a simulation-based project developed using Wokwi. It monitors classroom environmental conditions and automates classroom lighting and ventilation flap control based on sensor readings.The system uses an ESP32 microcontroller to collect sensor data, process the readings, control the connected components, and upload monitoring data to ThingSpeak.

Components Used

- ESP32 DevKit
- DHT22 Temperature and Humidity Sensor
- LDR (Light Dependent Resistor)
- PIR Motion Sensor
- Relay Module
- LED 
- Servo Motor

Technologies and Tools

- ESP32
- Arduino C++
- Wokwi Simulator
- ThingSpeak IoT Cloud
- Wi-Fi

Working Principle

1. Temperature and Humidity Monitoring:
          The DHT22 sensor measures classroom temperature and humidity.

2. Motion Detection:
         The PIR sensor detects human movement. The system uses a 60-second motion hold period to maintain the occupied state after the last detected movement.

3. Automatic Lighting Control:
             The LDR measures the light level. The relay controls the classroom LED based on occupancy and low-light conditions.

4. Automatic Ventilation Flap Control:
     The servo motor represents a motorized ventilation flap.

              - When the classroom is occupied and the temperature reaches 32°C or above, the servo moves to 90° (OPEN).
              - When the temperature reaches 28°C or below, the servo moves to 0° (CLOSED).
              - Between 28°C and 32°C, the servo maintains its previous position.
              - When the classroom is detected as vacant, the servo moves to the closed position.

5. Cloud Monitoring:
      The system uses Wi-Fi and ThingSpeak to upload classroom monitoring data.

    The following values are uploaded:

     - Temperature
     - Humidity
     - Light Level
     - Occupancy Status
     Data is uploaded at a 15-second interval.

Simulation:
       The complete project is simulated using Wokwi. The sensor readings and automation behavior can be tested by changing the sensor inputs in the simulator.
The servo motor represents the movement of a ventilation flap. The LED represents classroom lighting.

Project Limitations:

- The PIR sensor detects movement and cannot reliably identify a person who remains completely still.
- The project is currently implemented as a Wokwi simulation and has not been presented as a complete physical hardware installation.
- The servo motor simulates a ventilation flap; it does not produce actual airflow.

Future Improvements:

- Integrate an mmWave presence sensor for improved human presence detection.
- Implement the system using real hardware components.
- Improve classroom monitoring and automation.

Author: Dharshini
     
Developed as an ESP32-based Smart Classroom Monitoring and Automation project
