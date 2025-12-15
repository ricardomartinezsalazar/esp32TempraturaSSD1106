/*

	DHT22 temperature sensor driver

*/

#ifndef DHT22_H_
#define DHT22_H_
#include <esp_err.h>
#include <driver/gpio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_timer.h>

#define DHT_OK 0
#define DHT_CHECKSUM_ERROR -1
#define DHT_TIMEOUT_ERROR -2

class DHT22
{

public:
	DHT22(gpio_num_t gpio_pin);
	DHT22();
	void setDHTgpio(gpio_num_t gpio);
	void errorHandler(int response);
	int readDHT();
	float getHumidity();
	float getTemperature();

private:
	gpio_num_t DHTgpio;
	float humidity;
	float temperature;

	int getSignalLevel(int usTimeOut, bool state);
};

// == function prototypes =======================================

// void 	setDHTgpio(int gpio);
// void 	errorHandler(int response);
// int 	readDHT();
// float 	getHumidity();
// float 	getTemperature();
// int 	getSignalLevel( int usTimeOut, bool state );

#endif
