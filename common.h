#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <time.h>

#define ADMIN_PIN "1234"
#define CSV_FILE "users.csv"
#define TEMP_FILE "temp.csv"
#define MEDICINE_FILE "medicines.csv"
#define MEDICINE_TEMP_FILE "medicines_temp.csv"
#define SALES_FILE "transactions.csv"

struct User
{
    char username[30];
    char password[100];
    char role[20];
    char contact[100];
    char passkey[100];
};

struct Medicine
{
    char name[100];
    char category[100];
    int quantity;              // quantity is counted in strips/pata
    char importDate[30];
    char expiryDate[30];
    double price;              // price per strip/pata
};

#endif
