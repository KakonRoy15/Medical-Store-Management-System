#ifndef MEDICINE_H
#define MEDICINE_H

#include "common.h"

// Medicine CSV helpers and stock update
void ensureMedicineHeader(FILE *fp);
int readMedicine(FILE *fp, struct Medicine *m);
void writeMedicine(FILE *fp, struct Medicine m);
void printMedicine(struct Medicine m);
int updateStockQuantity(char medicineName[], int quantityToSubtract);

#endif
