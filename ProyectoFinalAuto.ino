void setup() {
  Serial.begin(115200); // Inicia comunicación serial
  Serial.println("ESP32 listo para recibir datos");
}

void loop() {
  if (Serial.available()) { // Si hay datos recibidos
    char c = Serial.read(); // Lee un carácter
    Serial.print("Recibido: "); 
    Serial.println(c);       // Muestra lo recibido
  }
}