# IoT Smart Pet Feeder & Health Monitor
This is an end-to-end IoT system designed to record an animal's feeding habits and provide detailed records/analysis of these feeding habits in an online portal.
The ESP8266 used to control the system is attached to:
- a small food scale (which contains a bowl that can be filled with food for a cat) to measure how much food a cat eats at once
- a proximity sensor to detect when a cat begins eating
- a button to register when the food bowl is refilled, and how much is in the bowl after
- an LED to warn the user/pet owner when the food bowl is empty and in need of refilling, and
- a button to turn the whole system on/off

Each feeding session is also uploaded to a database in the cloud and can be viewed on a dashboard, with detailed statistics and the ability to have an AI agent analyze your cat's feeding habits.
