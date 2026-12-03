#ifndef MANAGER_H
#define MANAGER_H

#include "common.h"

// Manager dashboard functions (stock, supplier, sales, purchase, profit/loss)
void managerMonitorStock(void);
void managerSupplier(void);
int parseSalesLine(char line[], char billID[], char customer[], char mobile[],
                   char medicine[], int *quantity, double *price,
                   double *gross, int *discount, double *discountAmount,
                   double *finalAmount, char date[]);
void managerTransactionHistory(void);
void logMedicinePurchase(char medicineName[], int quantity, double purchaseCost, char purchaseDate[]);
void managerPurchaseHistory(void);
int getAveragePurchaseCost(char medicineName[], double *averageCost);
void managerProfitLossReport(void);
void managerMenu(void);

#endif
