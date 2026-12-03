// Staff dashboard functions (medicine operations and billing)
#include "common.h"
#include "staff.h"
#include "utils.h"
#include "medicine.h"
#include "manager.h"

void staffAddMedicine()
{
    struct Medicine newM, m;
    FILE *fp, *temp;
    int found = 0;
    double purchaseCost;

    readTextInput("Enter Medicine Name: ", newM.name, sizeof(newM.name));
    readTextInput("Enter Medicine Category: ", newM.category, sizeof(newM.category));
    printf("Enter Quantity (strips/pata): "); scanf("%d", &newM.quantity);
    readTextInput("Enter Import Date (DD-MM-YYYY): ", newM.importDate, sizeof(newM.importDate));
    readTextInput("Enter Expiry Date (DD-MM-YYYY): ", newM.expiryDate, sizeof(newM.expiryDate));
    printf("Enter Price per strip/pata (selling price): ");
    if(scanf("%lf", &newM.price) != 1)
    {
        while(getchar() != '\n') { }
        printf("\nInvalid selling price.\n");
        return;
    }
    printf("Enter Purchase Cost per strip/pata: ");
    if(scanf("%lf", &purchaseCost) != 1)
    {
        while(getchar() != '\n') { }
        printf("\nInvalid purchase cost.\n");
        return;
    }

    if(newM.quantity <= 0 || newM.price < 0 || purchaseCost < 0)
    {
        printf("\nQuantity must be positive and price cannot be negative.\n");
        return;
    }

    fp = fopen(MEDICINE_FILE, "r");
    temp = fopen(MEDICINE_TEMP_FILE, "w");
    if(temp == NULL)
    {
        if(fp) fclose(fp);
        printf("\nFile Opening Error!\n");
        return;
    }
    fprintf(temp, "MedicineName,Category,Quantity,ImportDate,ExpiryDate,Price\n");

    if(fp != NULL)
    {
        while(readMedicine(fp, &m))
        {
            if(sameText(m.name, newM.name))
            {
                m.quantity += newM.quantity;
                // Keep the original record details/price, update stock quantity.
                found = 1;
            }
            writeMedicine(temp, m);
        }
        fclose(fp);
    }
    if(!found)
        writeMedicine(temp, newM);
    fclose(temp);
    remove(MEDICINE_FILE);
    rename(MEDICINE_TEMP_FILE, MEDICINE_FILE);
    logMedicinePurchase(newM.name, newM.quantity, purchaseCost, newM.importDate);
    printf("\nMedicine added to stock successfully!\n");
}

void staffDeleteMedicine()
{
    char name[100];
    struct Medicine m;
    FILE *fp, *temp;
    int found = 0;

    readTextInput("Enter Medicine Name to delete: ", name, sizeof(name));
    fp = fopen(MEDICINE_FILE, "r");
    if(fp == NULL)
    {
        printf("\nNo medicine stock file found.\n");
        return;
    }
    temp = fopen(MEDICINE_TEMP_FILE, "w");
    if(temp == NULL)
    {
        fclose(fp); printf("\nFile Opening Error!\n"); return;
    }
    fprintf(temp, "MedicineName,Category,Quantity,ImportDate,ExpiryDate,Price\n");
    while(readMedicine(fp, &m))
    {
        if(sameText(m.name, name))
            found = 1;
        else
            writeMedicine(temp, m);
    }
    fclose(fp); fclose(temp);
    if(found)
    {
        remove(MEDICINE_FILE);
        rename(MEDICINE_TEMP_FILE, MEDICINE_FILE);
        printf("\nMedicine record deleted from stock successfully.\n");
    }
    else
    {
        remove(MEDICINE_TEMP_FILE);
        printf("\nMedicine not found in stock.\n");
    }
}

void staffSearchMedicine()
{
    char name[100];
    struct Medicine m;
    FILE *fp;
    int found = 0;

    readTextInput("Enter Medicine Name to search: ", name, sizeof(name));
    fp = fopen(MEDICINE_FILE, "r");
    if(fp == NULL)
    {
        printf("\nStock Out / No stock records found.\n");
        return;
    }
    while(readMedicine(fp, &m))
    {
        if(sameText(m.name, name))
        {
            printMedicine(m); found = 1; break;
        }
    }
    fclose(fp);
    if(!found) printf("\n%s: STOCK OUT (medicine not found)\n", name);
}

void staffFilterMedicine()
{
    char category[100];
    struct Medicine m;
    FILE *fp;
    int found = 0;

    readTextInput("Enter Medicine Category to filter: ", category, sizeof(category));
    fp = fopen(MEDICINE_FILE, "r");
    if(fp == NULL)
    {
        printf("\nNo medicine stock records found.\n"); return;
    }
    printf("\n========== MEDICINES IN %s CATEGORY ==========\n", category);
    while(readMedicine(fp, &m))
    {
        if(sameText(m.category, category))
        {
            printMedicine(m); found = 1;
        }
    }
    fclose(fp);
    if(!found) printf("\nNo medicine found in this category.\n");
}

#define MAX_BILL_ITEMS 50

void staffProcessBill()
{
    struct Medicine items[MAX_BILL_ITEMS], stockMedicine;
    char customerName[100], mobile[30], date[30], billID[40];
    int quantities[MAX_BILL_ITEMS], count = 0, i, j, choice;
    int discountChoice, discountPercent = 0, updated = 0;
    double grossTotal = 0.0, discountAmount, finalTotal;
    FILE *sales;

    printf("\n========== MULTIPLE MEDICINE BILLING ==========\n");
    while(count < MAX_BILL_ITEMS)
    {
        char medicineName[100];
        int quantity, found = 0;
        readTextInput("\nEnter Medicine Name: ", medicineName, sizeof(medicineName));

        // Avoid duplicate medicine lines; combine their quantities.
        for(i = 0; i < count; i++)
            if(sameText(items[i].name, medicineName)) { found = 1; break; }

        FILE *fp = fopen(MEDICINE_FILE, "r");
        if(fp == NULL) { printf("\nNo stock available.\n"); return; }
        found = 0;
        while(readMedicine(fp, &stockMedicine))
            if(sameText(stockMedicine.name, medicineName)) { found = 1; break; }
        fclose(fp);
        if(!found || stockMedicine.quantity <= 0)
        {
            printf("\nMedicine is STOCK OUT / not found. Try another medicine.\n");
            continue;
        }

        printf("Available stock: %d strips/pata\n", stockMedicine.quantity);
        printf("Unit price: %.2lf\n", stockMedicine.price);
        printf("Enter Quantity (strips/pata): ");
        if(scanf("%d", &quantity) != 1)
        {
            while(getchar() != '\n') { }
            printf("Invalid quantity. Bill cancelled.\n"); return;
        }
        if(quantity <= 0 || quantity > stockMedicine.quantity)
        {
            printf("\nInvalid quantity or insufficient stock.\n");
            continue;
        }

        if(i < count && sameText(items[i].name, medicineName))
        {
            if(quantities[i] + quantity > stockMedicine.quantity)
            {
                printf("Combined quantity exceeds available stock.\n");
                continue;
            }
            quantities[i] += quantity;
        }
        else
        {
            items[count] = stockMedicine;
            quantities[count] = quantity;
            count++;
        }

        printf("Medicine added to bill.\n");
        printf("1. Add Another Medicine\n2. Finish Bill\nChoose: ");
        if(scanf("%d", &choice) != 1)
        {
            while(getchar() != '\n') { }
            printf("Invalid choice. Bill cancelled.\n"); return;
        }
        if(choice == 2) break;
        if(choice != 1) { printf("Invalid choice. Bill cancelled.\n"); return; }
    }
    if(count == 0) { printf("\nNo medicine added. Bill cancelled.\n"); return; }

    readTextInput("Enter Customer Name: ", customerName, sizeof(customerName));
    readTextInput("Enter Customer Mobile Number: ", mobile, sizeof(mobile));
    readTextInput("Enter Purchasing Date (DD-MM-YYYY): ", date, sizeof(date));

    printf("\n========== DISCOUNT OPTIONS ==========\n");
    printf("1. No Discount (0%%)\n2. 5%% Discount\n3. 10%% Discount\n4. 15%% Discount\n5. 20%% Discount\n");
    printf("Choose discount: ");
    if(scanf("%d", &discountChoice) != 1)
    {
        while(getchar() != '\n') { }
        printf("Invalid discount option. Bill cancelled.\n"); return;
    }
    switch(discountChoice)
    {
        case 1: discountPercent = 0; break;
        case 2: discountPercent = 5; break;
        case 3: discountPercent = 10; break;
        case 4: discountPercent = 15; break;
        case 5: discountPercent = 20; break;
        default: printf("Invalid discount option. Bill cancelled.\n"); return;
    }

    for(i = 0; i < count; i++) grossTotal += items[i].price * quantities[i];
    discountAmount = grossTotal * discountPercent / 100.0;
    finalTotal = grossTotal - discountAmount;
    sprintf(billID, "B%ld%03d", (long)time(NULL), rand() % 1000);

    // Open sales file before changing stock so an open failure cannot lose stock.
    sales = fopen(SALES_FILE, "a+");
    if(sales == NULL) { printf("\nUnable to save transaction. Bill cancelled.\n"); return; }

    for(i = 0; i < count; i++)
    {
        if(!updateStockQuantity(items[i].name, quantities[i]))
        {
            // Restore stock for any earlier lines in this bill.
            for(j = 0; j < updated; j++)
                updateStockQuantity(items[j].name, -quantities[j]);
            fclose(sales);
            printf("\nStock update failed. Bill cancelled; earlier stock changes restored.\n");
            return;
        }
        updated++;
    }

    fseek(sales, 0, SEEK_END);
    if(ftell(sales) == 0)
        fprintf(sales, "BillID,CustomerName,Mobile,MedicineName,Quantity,UnitPrice,GrossAmount,DiscountPercent,DiscountAmount,FinalAmount,PurchasingDate\n");

    for(i = 0; i < count; i++)
    {
        double lineGross = items[i].price * quantities[i];
        double lineDiscount = lineGross * discountPercent / 100.0;
        double lineFinal = lineGross - lineDiscount;
        fprintf(sales, "%s,%s,%s,%s,%d,%.2lf,%.2lf,%d,%.2lf,%.2lf,%s\n",
                billID, customerName, mobile, items[i].name, quantities[i],
                items[i].price, lineGross, discountPercent, lineDiscount,
                lineFinal, date);
    }
    fclose(sales);

    printf("\n============================================================\n");
    printf("                    MEDICAL BILL\n");
    printf("============================================================\n");
    printf("Bill ID       : %s\n", billID);
    printf("Customer      : %s\n", customerName);
    printf("Mobile        : %s\n", mobile);
    printf("------------------------------------------------------------\n");
    printf("%-20s %8s %12s %12s\n", "Medicine", "Quantity", "Unit Price", "Amount");
    printf("------------------------------------------------------------\n");
    for(i = 0; i < count; i++)
        printf("%-20s %8d %12.2lf %12.2lf\n", items[i].name,
               quantities[i], items[i].price, items[i].price * quantities[i]);
    printf("------------------------------------------------------------\n");
    printf("Gross Amount  : %.2lf\n", grossTotal);
    printf("Discount      : %d%% (%.2lf)\n", discountPercent, discountAmount);
    printf("Total Amount  : %.2lf\n", finalTotal);
    printf("Purchase Date : %s\n", date);
    printf("============================================================\n");
    printf("Bill saved in %s and stock updated.\n", SALES_FILE);
}

// ========================================
// STAFF MENU
// ========================================

void staffMenu()
{
    int choice;

    while(1)
    {
        printf("\n========== STAFF DASHBOARD ==========\n");
        printf("1. Adjust Stock\n");
        printf("2. Search Medicine\n");
        printf("3. Filter Medicine\n");
        printf("4. Process Bill\n");
        printf("5. Log Out\n");

        printf("\nEnter your choice: ");
        scanf("%d", &choice);

        switch(choice)
        {
            case 1:
            {
                int stockChoice;

                printf("\n========== ADJUST STOCK ==========\n");
                printf("1. Add Medicine\n");
                printf("2. Delete Medicine\n");
                printf("3. Back\n");

                printf("\nEnter your choice: ");
                scanf("%d", &stockChoice);

                switch(stockChoice)
                {
                    case 1:
                        staffAddMedicine();
                        break;

                    case 2:
                        staffDeleteMedicine();
                        break;

                    case 3:
                        printf("\nReturning to Staff Dashboard...\n");
                        break;

                    default:
                        printf("\nInvalid Choice!\n");
                }
                break;
            }

            case 2:
                staffSearchMedicine();
                break;

            case 3:
                staffFilterMedicine();
                break;

            case 4:
                staffProcessBill();
                break;

            case 5:
                printf("\nStaff Logged Out Successfully!\n");
                return;

            default:
                printf("\nInvalid Choice!\n");
        }
    }
}
