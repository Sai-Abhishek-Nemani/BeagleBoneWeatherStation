#include <stdio.h>
#include <stdlib.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>       //include all the header files
#include<lcd_pcf_io.h>
#include<bmp280.h>
#include<bmp280_defs.h>

// GPIO path for LDR sensor
#define GPIO_PATH "/sys/class/gpio/gpio30/value"

// File pointer for CSV
FILE *csv_file;

// Function to write data to CSV
void write_to_csv(float temperature, float pressure, const char *ldr_state) {
    time_t now = time(NULL);
    char time_buffer[20];
    strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%d %H:%M:%S", localtime(&now));

    fprintf(csv_file, "%s,%.2f,%.2f,%s\n", time_buffer, temperature, pressure, ldr_state);
    fflush(csv_file); // Ensure data is written immediately
}

// Function to read BMP280 sensor
void *read_bmp280(void *arg) {
    // Create I2C bus
    int file;
    char *bus = "/dev/i2c-2";
    if ((file = open(bus, O_RDWR)) < 0) {
        printf("Failed to open the bus. \n");
        pthread_exit(NULL);
    }
    // Get I2C device, BMP280 I2C address is 0x76
    ioctl(file, I2C_SLAVE, 0x76);

    // Calibration data and coefficient processing
    char reg[1] = {0x88};
    write(file, reg, 1);
    char b1[24] = {0};
    if (read(file, b1, 24) != 24) {
        printf("Error: Input/Output error \n");
        close(file);
        pthread_exit(NULL);
    }

    // Temperature calibration coefficients required to calculate the temperature
    int dig_T1 = (b1[0] + b1[1] * 256);
    int dig_T2 = (b1[2] + b1[3] * 256);
    if (dig_T2 > 32767) dig_T2 -= 65536;
    int dig_T3 = (b1[4] + b1[5] * 256);
    if (dig_T3 > 32767) dig_T3 -= 65536;

    // Pressure calibration coefficients required to calculate the pressure
    int dig_P1 = (b1[6] + b1[7] * 256);
    int dig_P2 = (b1[8] + b1[9] * 256);
    if (dig_P2 > 32767) dig_P2 -= 65536;
    int dig_P3 = (b1[10] + b1[11] * 256);
    if (dig_P3 > 32767) dig_P3 -= 65536;
    int dig_P4 = (b1[12] + b1[13] * 256);
    if (dig_P4 > 32767) dig_P4 -= 65536;
    int dig_P5 = (b1[14] + b1[15] * 256);
    if (dig_P5 > 32767) dig_P5 -= 65536;
    int dig_P6 = (b1[16] + b1[17] * 256);
    if (dig_P6 > 32767) dig_P6 -= 65536;
    int dig_P7 = (b1[18] + b1[19] * 256);
    if (dig_P7 > 32767) dig_P7 -= 65536;
    int dig_P8 = (b1[20] + b1[21] * 256);
    if (dig_P8 > 32767) dig_P8 -= 65536;
    int dig_P9 = (b1[22] + b1[23] * 256);
    if (dig_P9 > 32767) dig_P9 -= 65536;

    // Normal mode, temp and pressure over sampling rate = 1
    char config[2] = {0xF4, 0x27};
    write(file, config, 2);
    config[0] = 0xF5;
    config[1] = 0xA0;
    write(file, config, 2);

    while (1) {
        // Read 6 bytes of data
        reg[0] = 0xF7;
        write(file, reg, 1);
        char data[6] = {0};
        read(file, data, 6);

        // Temperature calculations
        long adc_t = ((long)(data[3] * 65536 + (data[4] * 256) + (data[5] & 0xF0))) / 16;
        float var1 = (((float)adc_t) / 16384.0 - ((float)dig_T1) / 1024.0) * ((float)dig_T2);
        float var2 = ((((float)adc_t) / 131072.0 - ((float)dig_T1) / 8192.0) *
                      (((float)adc_t) / 131072.0 - ((float)dig_T1) / 8192.0)) * ((float)dig_T3);
        float t_fine = var1 + var2;
        float cTemp = t_fine / 5120.0;

        // Pressure calculations
        long adc_p = ((long)(data[0] * 65536 + (data[1] * 256) + (data[2] & 0xF0))) / 16;
        var1 = (((float)t_fine) / 2.0) - 64000.0;
        var2 = var1 * var1 * ((float)dig_P6) / 32768.0;
        var2 = var2 + var1 * ((float)dig_P5) * 2.0;
        var2 = (var2 / 4.0) + (((float)dig_P4) * 65536.0);
        var1 = (((float)dig_P3) * var1 * var1 / 524288.0 + ((float)dig_P2) * var1) / 524288.0;
        var1 = (1.0 + var1 / 32768.0) * ((float)dig_P1);
        float pressure = 0.0;
        if (var1 != 0.0) {
            pressure = 1048576.0 - (float)adc_p;
            pressure = (pressure - (var2 / 4096.0)) * 6250.0 / var1;
            var1 = ((float)dig_P9) * pressure * pressure / 2147483648.0;
            var2 = pressure * ((float)dig_P8) / 32768.0;
            pressure = pressure + (var1 + var2 + ((float)dig_P7)) / 16.0;
        }

        printf("BMP280 Temperature: %.2f C, Pressure: %.2f Pa\n", cTemp, pressure);
        write_to_csv(cTemp, pressure, "N/A"); // Write to CSV, LDR state will be updated by other thread
        sleep(1); // Delay 1 second
    }
}

// Function to read LDR sensor
void *read_ldr(void *arg) {
    FILE *fp;
    char value;
    while (1) {
        fp = fopen(GPIO_PATH, "r");
        if (fp == NULL) {
            perror("Error opening GPIO file");
            pthread_exit(NULL);
        }
        if (fread(&value, 1, 1, fp) != 1) {
            perror("Error reading GPIO value");
            fclose(fp);
            pthread_exit(NULL);
        }
        fclose(fp);
        int state = (value == '1') ? 1 : 0;
        const char *ldr_state = state ? "darkness" : "Light Detected";
        printf("LDR State: %s\n", ldr_state);
        write_to_csv(0.0, 0.0, ldr_state); // Write LDR state, temperature and pressure set to 0
        usleep(1000000); // Delay 500ms
    }
}

int main() {
    pthread_t thread1, thread2;

    // Open CSV file
    csv_file = fopen("sensor_data.csv", "w");
    if (csv_file == NULL) {
        perror("Error opening CSV file");
        return 1;
    }
    fprintf(csv_file, "Timestamp,Temperature (C),Pressure (Pa),LDR State\n");
    // Create threads
    if (pthread_create(&thread1, NULL, read_bmp280, NULL)) {
        fprintf(stderr, "Error creating BMP280 thread\n");
        fclose(csv_file);
        return 1;
    }
    if (pthread_create(&thread2, NULL, read_ldr, NULL)) {
        fprintf(stderr, "Error creating LDR thread\n");
        fclose(csv_file);
        return 1;
    }

    // Wait for threads to finish (they won't in this case as they run indefinitely)
    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);

    // Close the CSV file
    fclose(csv_file);

    return 0;
}


