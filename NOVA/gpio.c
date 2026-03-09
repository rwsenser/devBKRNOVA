
#include <stdio.h>
#include <stdlib.h>
#include <wiringPi.h>

int main(void)
{
    // Red LED: Physical pin 18, BCM GPIO24, and WiringPi pin 5.
    const int led = 21 ; //### Yellow Physical pin 29, BCM GPIO5, and WiringPi pin 21. ###// 5;

    wiringPiSetup();

    fprintf(stderr, "Running on Raspberry Pi revision %d\n", piBoardRev());

    pinMode(led, OUTPUT);

    while (1) {
        digitalWrite(led, HIGH);
        delay(500);
        digitalWrite(led, LOW);
        delay(500);
    }

    return 0;
}