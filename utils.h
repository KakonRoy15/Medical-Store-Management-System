#ifndef UTILS_H
#define UTILS_H

#include "common.h"

// Utility functions (password input, encryption, validation, text input, date parsing)
int validateContact(char contact[]);
void getPassword(char prompt[], char password[], int size);
void encryptPassword(char password[], char encrypted[]);
void decryptPassword(char encrypted[], char password[]);
int isHexEncoded(char text[]);
int sameText(char a[], char b[]);
void readTextInput(char prompt[], char output[], int size);
int parseMedicineDate(const char date[], struct tm *result);

#endif
