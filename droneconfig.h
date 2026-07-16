#ifndef DRONECONFIG_H
#define DRONECONFIG_H

#include <stdint.h>

struct dronebank {
    char name[25];
    char password[65];
    char phonenum[12];
    char dronetype[20];
    char registertime[40];  // YYYY-MM-DD_HH:MM:SS (no spaces)
    float weight;
};

struct flyapply {
    char dronetype[20];
    char applytime[40];      // simple token or timestamp string
    char applyaddress[50];
    char applyreason[100];
    char logtime[40];        // YYYY-MM-DD_HH:MM:SS (no spaces)
    char certificate[20];
    uint8_t passstatus;
};

void load(void);
void menu(void);

#endif
