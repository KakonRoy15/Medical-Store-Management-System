// Medicine CSV helpers and stock update
#include "common.h"
#include "medicine.h"
#include "utils.h"

void ensureMedicineHeader(FILE *fp)
{
    if(ftell(fp) == 0)
        fprintf(fp, "MedicineName,Category,Quantity,ImportDate,ExpiryDate,Price\n");
}

int readMedicine(FILE *fp, struct Medicine *m)
{
    char line[600];
    while(fgets(line, sizeof(line), fp))
    {
        if(sscanf(line, "%99[^,],%99[^,],%d,%29[^,],%29[^,],%lf",
                  m->name, m->category, &m->quantity,
                  m->importDate, m->expiryDate, &m->price) == 6)
        {
            if(strcmp(m->name, "MedicineName") == 0) continue;
            return 1;
        }
    }
    return 0;
}

void writeMedicine(FILE *fp, struct Medicine m)
{
    fprintf(fp, "%s,%s,%d,%s,%s,%.2lf\n",
            m.name, m.category, m.quantity,
            m.importDate, m.expiryDate, m.price);
}

void printMedicine(struct Medicine m)
{
    printf("\nMedicine Name : %s\n", m.name);
    printf("Category      : %s\n", m.category);
    printf("Quantity      : %d strips/pata\n", m.quantity);
    printf("Import Date   : %s\n", m.importDate);
    printf("Expiry Date   : %s\n", m.expiryDate);
    printf("Price/strip   : %.2lf\n", m.price);
    if(m.quantity <= 0)
        printf("Status        : STOCK OUT\n");
}

int updateStockQuantity(char medicineName[], int quantityToSubtract)
{
    struct Medicine m;
    FILE *fp = fopen(MEDICINE_FILE, "r");
    FILE *temp = fopen(MEDICINE_TEMP_FILE, "w");
    int found = 0, enough = 0;
    if(temp == NULL)
    {
        if(fp) fclose(fp);
        return 0;
    }
    fprintf(temp, "MedicineName,Category,Quantity,ImportDate,ExpiryDate,Price\n");
    if(fp != NULL)
    {
        while(readMedicine(fp, &m))
        {
            if(sameText(m.name, medicineName))
            {
                found = 1;
                if(m.quantity >= quantityToSubtract)
                {
                    m.quantity -= quantityToSubtract;
                    enough = 1;
                }
                else enough = 0;
            }
            writeMedicine(temp, m);
        }
        fclose(fp);
    }
    fclose(temp);
    if(found && enough)
    {
        remove(MEDICINE_FILE);
        rename(MEDICINE_TEMP_FILE, MEDICINE_FILE);
        return 1;
    }
    remove(MEDICINE_TEMP_FILE);
    return 0;
}
