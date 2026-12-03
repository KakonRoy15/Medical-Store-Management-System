#ifndef USER_H
#define USER_H

#include "common.h"

// User accounts: CSV storage, registration, login, password recovery
void writeCSVHeader(FILE *fp);
int readUser(FILE *fp, struct User *u);
void writeUser(FILE *fp, struct User u);
void migratePassKeysToEncryptedCSV(void);
void registrationMenu(void);
int validatePassword(char password[]);
int userExists(char username[]);
void registerUser(char role[]);
int loginUser(char username[], char role[]);
void recoverPassword(char selectedRole[]);

#endif
