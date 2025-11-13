To compile:
sh compile.sh

To run:
./i2c


/*--------------------submitted by---------------------------
Group-6:
Sai Abhishek Nemani (G01462099)
Sanjana  Vegesna (G01447619)
Deepika Hemant Tendulkar (G01451861)
Krishna Charan Kadiyala (G01445949)
Nihal reddy cheruku (G01455466)

Dependencies:
bmp280.h
bmp280_defs.h
lcd_pcf_io.h
lcd_pcf_io.c
lcdi2c.c


Hardware:
BMP280 sensor
Light Dependant Resistor
LCD display

Connections:
LDR Connection: 

The DO(Digital output) pin is connected to GPIO 30 on BeagleBone Black  

The GND pin to ground 

Other end VCC pin to 5V power supply. 

 

BMP280 Connection: 

VCC for power to 3.3v on beagle bone. 

GND pin to ground 

SDA to P9_20 on BBB (i2c) 

SCL to P9_19 on BBB (i2c) 

 

LCD Display (1602) with PCF8574T backpack module: 

GND pin to Ground 

VCC pin to 3.3v  

SDA pin to P9_20 (i2c) 

SCL pin to p9_19 (i2c)


PREEMPT-RT
This project demonstrates the execution of a Project in a real-time Linux environment using the PREEMPT-RT patch. The code is designed to leverage real-time capabilities to ensure deterministic behavior, critical for applications requiring low-latency and predictable response times.
commands used:
uname -a
gcc -o csvlogging lcd_pcf_io.c csvlogging.c -lpthread
sudo chrt -f 99 ./csvlogging
sudo cyclictest -t1 -p99 -n -i 1000

*************/



