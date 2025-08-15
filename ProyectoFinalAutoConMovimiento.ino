#include <ESP8266WiFi.h>
#include <ESPAsyncTCP.h>
#include <ESPAsyncWebServer.h>

// Configuración WiFi
const char* ssid = "tp_link BAC1";
const char* password = "Atisha98";

// Pines para el HC-SR04
const int trigPin = D5;  // GPIO14
const int echoPin = D6;  // GPIO12

// Pines para el puente H (L298N)
#define IN1 D1  // GPIO5
#define IN2 D2  // GPIO4
#define IN3 D3  // GPIO0
#define IN4 D4  // GPIO2

// Variables
float distance = 0;
AsyncWebServer server(80);

// HTML con interfaz mejorada
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html>
<head>
  <title>Control de Robot con Radar</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    body {
      font-family: Arial, sans-serif;
      text-align: center;
      background: #f0f0f0;
      margin: 0;
      padding: 20px;
    }
    .container {
      max-width: 800px;
      margin: 0 auto;
      background: white;
      padding: 20px;
      border-radius: 10px;
      box-shadow: 0 0 10px rgba(0,0,0,0.1);
    }
    .distance-box {
      font-size: 24px;
      margin: 20px;
      padding: 15px;
      background: #3498db;
      color: white;
      border-radius: 5px;
      display: inline-block;
    }
    .control-panel {
      margin: 30px 0;
    }
    .btn {
      padding: 12px 24px;
      margin: 5px;
      font-size: 16px;
      border: none;
      border-radius: 5px;
      cursor: pointer;
      transition: 0.3s;
    }
    .btn:active {
      transform: scale(0.95);
    }
    .btn-forward {
      background: #2ecc71;
      color: white;
    }
    .btn-back {
      background: #e74c3c;
      color: white;
    }
    .btn-left {
      background: #f39c12;
      color: white;
    }
    .btn-right {
      background: #3498db;
      color: white;
    }
    .btn-stop {
      background: #7f8c8d;
      color: white;
    }
  </style>
</head>
<body>
  <div class="container">
    <h1>Control de Robot con Radar</h1>
    
    <div class="distance-box">
      Distancia: <span id="distanceValue">0</span> cm
    </div>

    <div class="control-panel">
      <button class="btn btn-forward" onmousedown="move('forward')" ontouchstart="move('forward')" onmouseup="stop()" ontouchend="stop()">Adelante</button><br>
      <button class="btn btn-left" onmousedown="move('left')" ontouchstart="move('left')" onmouseup="stop()" ontouchend="stop()">Izquierda</button>
      <button class="btn btn-stop" onmousedown="stop()" ontouchstart="stop()">STOP</button>
      <button class="btn btn-right" onmousedown="move('right')" ontouchstart="move('right')" onmouseup="stop()" ontouchend="stop()">Derecha</button><br>
      <button class="btn btn-back" onmousedown="move('back')" ontouchstart="move('back')" onmouseup="stop()" ontouchend="stop()">Atras</button>
    </div>
  </div>

  <script>
    function move(direction) {
      fetch('/control?cmd=' + direction);
    }
    function stop() {
      fetch('/control?cmd=stop');
    }

    // Actualizar distancia cada segundo
    setInterval(() => {
      fetch('/data')
        .then(response => response.json())
        .then(data => {
          document.getElementById('distanceValue').textContent = data.distance.toFixed(2);
        });
    }, 1000);
  </script>
</body>
</html>
)rawliteral";

// Función para medir distancia
float getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  long duration = pulseIn(echoPin, HIGH);
  return duration * 0.034 / 2;
}

// Control de motores
void moveRobot(String command) {
  if (command == "forward") {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } else if (command == "back") {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
  } else if (command == "left") {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } else if (command == "right") {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
  } else if (command == "stop") {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
  }
}

void setup() {
  Serial.begin(9600);
  
  // Configurar pines
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  
  // Iniciar WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  // Configurar rutas del servidor
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){
    distance = getDistance();
    String json = "{\"distance\":" + String(distance) + "}";
    request->send(200, "application/json", json);
  });
  
  server.on("/control", HTTP_GET, [](AsyncWebServerRequest *request){
    String command = request->arg("cmd");
    moveRobot(command);
    request->send(200, "text/plain", "OK");
  });

  // Iniciar servidor
  server.begin();
}

void loop() {
  delay(100);
}