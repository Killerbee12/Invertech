#include <SPISlave.h>

volatile bool dataReceived = false;
char receivedData[32];
char responseData[] = "RESP:OK";

void setup() {
  Serial.begin(115200);
  Serial.println("ESP8266 como esclavo SPI");

  // Inicializar el esclavo SPI
  SPISlave.onData([](uint8_t * data, size_t len) {
    memcpy(receivedData, data, len);
    receivedData[len] = '\0';
    dataReceived = true;
  });

  SPISlave.onRequest([]() {
    // Respuesta en la siguiente transacción
    SPISlave.queue(reinterpret_cast<uint8_t *>(responseData), sizeof(responseData));
  });

  SPISlave.begin();
}

void loop() {
  if (dataReceived) {
    Serial.print("Datos recibidos: ");
    Serial.println(receivedData);
    dataReceived = false;
  }
}
