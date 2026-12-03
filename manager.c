// Manager dashboard functions (stock, supplier, sales, purchase, profit/loss)
#include "common.h"
#include "manager.h"
#include "utils.h"
#include "medicine.h"
#include "staff.h"

// ========================================
// MANAGER HELPER FUNCTIONS
// ========================================

// View medicine expiry dates or medicines with low stock.
void managerMonitorStock()
{
    int choice;
    int found = 0;
    int daysLeft;
    struct Medicine m;
    struct tm expiryDate, todayDate;
    time_t now = time(NULL), today;
    FILE *fp;

    {
        struct tm *currentDate = localtime(&now);
        if(currentDate == NULL)
        {
            printf("\nUnable to read current date.\n");
            return;
        }
        todayDate = *currentDate;
    }
    todayDate.tm_hour = 0;
    todayDate.tm_min = 0;
    todayDate.tm_sec = 0;
    today = mktime(&todayDate);

    printf("\n========== MONITOR STOCK ==========\n");
    printf("1. View Expiry Dates\n");
    printf("2. View Low Stock\n");
    printf("3. View Expired Medicines\n");
    printf("4. View Near Expiry Medicines (within 30 days)\n");
    printf("5. Back\n");
    printf("\nEnter your choice: ");

    if(scanf("%d", &choice) != 1)
    {
        while(getchar() != '\n') { }
        printf("\nInvalid Choice!\n");
        return;
    }

    if(choice == 5)
    {
        printf("\nReturning to Manager Dashboard...\n");
        return;
    }

    if(choice < 1 || choice > 4)
    {
        printf("\nInvalid Choice!\n");
        return;
    }

    fp = fopen(MEDICINE_FILE, "r");
    if(fp == NULL)
    {
        printf("\nNo Medicine Records Found!\n");
        return;
    }

    if(choice == 1)
        printf("\n========== MEDICINE EXPIRY DATES ==========\n");
    else if(choice == 2)
        printf("\n========== LOW STOCK MEDICINES ==========\n");
    else if(choice == 3)
        printf("\n========== EXPIRED MEDICINES ==========\n");
    else
        printf("\n========== NEAR EXPIRY MEDICINES ==========\n");

    while(readMedicine(fp, &m))
    {
        if(choice == 1)
        {
            printf("\nMedicine Name : %s\n", m.name);
            printf("Expiry Date   : %s\n", m.expiryDate);
            if(parseMedicineDate(m.expiryDate, &expiryDate))
            {
                daysLeft = (int)(difftime(mktime(&expiryDate), today) / 86400.0);
                if(daysLeft < 0)
                    printf("Status        : EXPIRED\n");
                else if(daysLeft <= 30)
                    printf("Status        : NEAR EXPIRY (%d days left)\n", daysLeft);
                else
                    printf("Status        : VALID\n");
            }
            else
                printf("Status        : INVALID DATE FORMAT\n");
            found = 1;
        }
        else if(choice == 2 && m.quantity <= 10)
        {
            printMedicine(m);
            found = 1;
        }
        else if((choice == 3 || choice == 4) &&
                parseMedicineDate(m.expiryDate, &expiryDate))
        {
            daysLeft = (int)(difftime(mktime(&expiryDate), today) / 86400.0);
            if((choice == 3 && daysLeft < 0) ||
               (choice == 4 && daysLeft >= 0 && daysLeft <= 30))
            {
                printMedicine(m);
                if(daysLeft < 0)
                    printf("Expiry Status : EXPIRED\n");
                else
                    printf("Expiry Status : Expires in %d day(s)\n", daysLeft);
                found = 1;
            }
        }
    }

    if(!found)
    {
        if(choice == 2)
            printf("\nNo Low Stock Medicines Found!\n");
        else if(choice == 3)
            printf("\nNo Expired Medicines Found!\n");
        else if(choice == 4)
            printf("\nNo Near Expiry Medicines Found!\n");
        else
            printf("\nNo Medicine Records Found!\n");
    }

    fclose(fp);
}

// Add and view supplier information.
void managerSupplier()
{
    int choice, found;
    char name[100], contact[100], address[200];
    char line[500];
    char sName[100], sContact[100], sAddress[200];
    FILE *fp, *temp;

    printf("\n========== SUPPLIER MANAGEMENT ==========\n");
    printf("1. Add Supplier\n");
    printf("2. View Suppliers\n");
    printf("3. Update Supplier\n");
    printf("4. Delete Supplier\n");
    printf("5. Back\n");
    printf("\nEnter your choice: ");

    if(scanf("%d", &choice) != 1)
    {
        while(getchar() != '\n') { }
        printf("\nInvalid Choice!\n");
        return;
    }

    if(choice == 1)
    {
        readTextInput("Enter Supplier Name: ", name, sizeof(name));
        readTextInput("Enter Contact: ", contact, sizeof(contact));
        readTextInput("Enter Address: ", address, sizeof(address));

        fp = fopen("suppliers.csv", "a+");
        if(fp == NULL)
        {
            printf("\nFile Opening Error!\n");
            return;
        }
        fseek(fp, 0, SEEK_END);
        if(ftell(fp) == 0)
            fprintf(fp, "Name,Contact,Address\n");
        fprintf(fp, "%s,%s,%s\n", name, contact, address);
        fclose(fp);
        printf("\nSupplier Added Successfully!\n");
    }
    else if(choice == 2)
    {
        fp = fopen("suppliers.csv", "r");
        if(fp == NULL)
        {
            printf("\nNo Supplier Records Found!\n");
            return;
        }
        printf("\n========== SUPPLIER LIST ==========\n");
        while(fgets(line, sizeof(line), fp))
        {
            if(sscanf(line, "%99[^,],%99[^,],%199[^\n]",
                      sName, sContact, sAddress) == 3 &&
               strcmp(sName, "Name") != 0)
            {
                printf("\nSupplier Name: %s\n", sName);
                printf("Contact      : %s\n", sContact);
                printf("Address      : %s\n", sAddress);
            }
        }
        fclose(fp);
    }
    else if(choice == 3 || choice == 4)
    {
        readTextInput("Enter Existing Supplier Name: ", name, sizeof(name));
        fp = fopen("suppliers.csv", "r");
        if(fp == NULL)
        {
            printf("\nNo Supplier Records Found!\n");
            return;
        }
        temp = fopen("suppliers_temp.csv", "w");
        if(temp == NULL)
        {
            fclose(fp);
            printf("\nUnable to create temporary file!\n");
            return;
        }

        found = 0;
        while(fgets(line, sizeof(line), fp))
        {
            if(sscanf(line, "%99[^,],%99[^,],%199[^\n]",
                      sName, sContact, sAddress) == 3)
            {
                if(strcmp(sName, "Name") == 0)
                {
                    fputs(line, temp);
                    continue;
                }
                if(sameText(sName, name))
                {
                    found = 1;
                    if(choice == 3)
                    {
                        readTextInput("Enter New Supplier Name: ", sName, sizeof(sName));
                        readTextInput("Enter New Contact: ", sContact, sizeof(sContact));
                        readTextInput("Enter New Address: ", sAddress, sizeof(sAddress));
                        fprintf(temp, "%s,%s,%s\n", sName, sContact, sAddress);
                    }
                    /* For delete, matching supplier is intentionally not copied. */
                }
                else
                    fprintf(temp, "%s,%s,%s\n", sName, sContact, sAddress);
            }
            else
                fputs(line, temp);
        }
        fclose(fp);
        fclose(temp);

        if(!found)
        {
            remove("suppliers_temp.csv");
            printf("\nSupplier Not Found!\n");
            return;
        }
        if(remove("suppliers.csv") != 0 || rename("suppliers_temp.csv", "suppliers.csv") != 0)
        {
            printf("\nCould not update supplier file. Keep suppliers_temp.csv for recovery.\n");
            return;
        }
        if(choice == 3)
            printf("\nSupplier Updated Successfully!\n");
        else
            printf("\nSupplier Deleted Successfully!\n");
    }
    else if(choice == 5)
        printf("\nReturning to Manager Dashboard...\n");
    else
        printf("\nInvalid Choice!\n");
}

// Read both the new multi-medicine transaction format and the older format.
// New: BillID,CustomerName,Mobile,MedicineName,Quantity,UnitPrice,GrossAmount,
//      DiscountPercent,DiscountAmount,FinalAmount,PurchasingDate
// Old: CustomerName,Mobile,MedicineName,Quantity,UnitPrice,GrossAmount,
//      DiscountPercent,DiscountAmount,FinalAmount,PurchasingDate
int parseSalesLine(char line[], char billID[], char customer[], char mobile[],
                   char medicine[], int *quantity, double *price,
                   double *gross, int *discount, double *discountAmount,
                   double *finalAmount, char date[])
{
    char first[100];
    int n;
    n = sscanf(line, "%99[^,]", first);
    if(n != 1) return 0;

    if(strcmp(first, "BillID") == 0 || strcmp(first, "CustomerName") == 0)
        return 0;

    // New format has 10 commas (11 fields); old format has 9 commas (10 fields).
    {
        int commas = 0;
        char *q;
        for(q = line; *q; q++) if(*q == ',') commas++;
        if(commas == 10)
        {
            return sscanf(line,
                "%99[^,],%99[^,],%99[^,],%99[^,],%d,%lf,%lf,%d,%lf,%lf,%29[^\n]",
                billID, customer, mobile, medicine, quantity, price,
                gross, discount, discountAmount, finalAmount, date) == 11;
        }
    }

    strcpy(billID, "OLD");
    return sscanf(line,
        "%99[^,],%99[^,],%99[^,],%d,%lf,%lf,%d,%lf,%lf,%29[^\n]",
        customer, mobile, medicine, quantity, price, gross, discount,
        discountAmount, finalAmount, date) == 10;
}

// View all transactions, daily sales, or monthly sales.
void managerTransactionHistory()
{
    int choice, quantity, discount;
    char line[800], billID[100], customer[100], mobile[100], medicine[100];
    char date[30], filterDate[30];
    double price, gross, discountAmount, finalAmount, totalSales = 0.0;
    int found = 0;
    FILE *fp;

    printf("\n========== TRANSACTION HISTORY ==========\n");
    printf("1. View All Transaction History\n");
    printf("2. Daily Sales Report\n");
    printf("3. Monthly Sales Report\n");
    printf("4. Purchase History\n");
    printf("5. Profit/Loss Report (Estimated)\n");
    printf("6. Back\n");
    printf("\nEnter your choice: ");

    if(scanf("%d", &choice) != 1)
    {
        while(getchar() != '\n') { }
        printf("\nInvalid Choice!\n");
        return;
    }
    if(choice == 6) return;
    if(choice == 4) { managerPurchaseHistory(); return; }
    if(choice == 5) { managerProfitLossReport(); return; }
    if(choice < 1 || choice > 5) { printf("\nInvalid Choice!\n"); return; }

    if(choice == 2)
        readTextInput("Enter Date (DD-MM-YYYY): ", filterDate, sizeof(filterDate));
    else if(choice == 3)
        readTextInput("Enter Month and Year (MM-YYYY): ", filterDate, sizeof(filterDate));

    fp = fopen(SALES_FILE, "r");
    if(fp == NULL) { printf("\nNo Transaction Records Found!\n"); return; }
    printf("\n========== SALES RECORDS ==========\n");

    while(fgets(line, sizeof(line), fp))
    {
        if(!parseSalesLine(line, billID, customer, mobile, medicine, &quantity,
                           &price, &gross, &discount, &discountAmount,
                           &finalAmount, date)) continue;
        if(choice == 2 && strcmp(date, filterDate) != 0) continue;
        if(choice == 3 && (strlen(date) < 7 || strcmp(date + 3, filterDate) != 0)) continue;

        printf("\nBill ID       : %s\n", billID);
        printf("Customer      : %s\n", customer);
        printf("Mobile        : %s\n", mobile);
        printf("Medicine      : %s\n", medicine);
        printf("Quantity      : %d\n", quantity);
        printf("Unit Price    : %.2lf\n", price);
        printf("Gross Amount  : %.2lf\n", gross);
        printf("Discount      : %d%% (%.2lf)\n", discount, discountAmount);
        printf("Total Amount  : %.2lf\n", finalAmount);
        printf("Purchase Date : %s\n", date);
        totalSales += finalAmount;
        found = 1;
    }
    fclose(fp);
    if(!found) printf("\nNo Matching Transaction Records Found!\n");
    printf("\n====================================\nTotal Sales Amount: %.2lf\n====================================\n", totalSales);
}

// Store each new stock purchase separately so a purchase history is available.
void logMedicinePurchase(char medicineName[], int quantity, double purchaseCost, char purchaseDate[])
{
    FILE *fp = fopen("purchases.csv", "a+");
    if(fp == NULL)
    {
        printf("Warning: Could not save this entry in purchases.csv.\n");
        return;
    }
    fseek(fp, 0, SEEK_END);
    if(ftell(fp) == 0)
        fprintf(fp, "MedicineName,Quantity,PurchaseUnitCost,PurchaseDate\n");
    fprintf(fp, "%s,%d,%.2lf,%s\n", medicineName, quantity, purchaseCost, purchaseDate);
    fclose(fp);
}

void managerPurchaseHistory()
{
    FILE *fp = fopen("purchases.csv", "r");
    char line[500], medicine[100], date[30];
    int quantity, found = 0;
    double cost;
    if(fp == NULL)
    {
        printf("\nNo Purchase History Found!\n");
        return;
    }
    printf("\n========== MEDICINE PURCHASE HISTORY ==========\n");
    while(fgets(line, sizeof(line), fp))
    {
        if(sscanf(line, "%99[^,],%d,%lf,%29[^\n]", medicine,
                  &quantity, &cost, date) == 4)
        {
            if(strcmp(medicine, "MedicineName") == 0)
                continue;
            printf("\nMedicine       : %s\n", medicine);
            printf("Quantity       : %d strips/pata\n", quantity);
            printf("Purchase Cost  : %.2lf per strip/pata\n", cost);
            printf("Purchase Date  : %s\n", date);
            printf("Total Cost     : %.2lf\n", quantity * cost);
            found = 1;
        }
    }
    fclose(fp);
    if(!found)
        printf("\nNo Purchase Records Found!\n");
}

int getAveragePurchaseCost(char medicineName[], double *averageCost)
{
    FILE *fp = fopen("purchases.csv", "r");
    char line[500], name[100], date[30];
    int quantity, totalQuantity = 0;
    double unitCost, totalCost = 0.0;
    if(fp == NULL)
        return 0;
    while(fgets(line, sizeof(line), fp))
    {
        if(sscanf(line, "%99[^,],%d,%lf,%29[^\n]", name,
                  &quantity, &unitCost, date) == 4 &&
           strcmp(name, "MedicineName") != 0 && sameText(name, medicineName))
        {
            totalQuantity += quantity;
            totalCost += quantity * unitCost;
        }
    }
    fclose(fp);
    if(totalQuantity == 0)
        return 0;
    *averageCost = totalCost / totalQuantity;
    return 1;
}

// Uses weighted-average recorded purchase cost; result is an estimate.
void managerProfitLossReport()
{
    FILE *fp = fopen(SALES_FILE, "r");
    char line[800], billID[100], customer[100], mobile[100], medicine[100], date[30];
    int quantity, discount, missingCost = 0, found = 0;
    double price, gross, discountAmount, finalAmount;
    double totalRevenue = 0.0, totalCost = 0.0, averageCost;
    if(fp == NULL) { printf("\nNo Sales Records Found!\n"); return; }

    while(fgets(line, sizeof(line), fp))
    {
        if(parseSalesLine(line, billID, customer, mobile, medicine, &quantity,
                          &price, &gross, &discount, &discountAmount,
                          &finalAmount, date))
        {
            totalRevenue += finalAmount;
            found = 1;
            if(getAveragePurchaseCost(medicine, &averageCost))
                totalCost += quantity * averageCost;
            else
                missingCost = 1;
        }
    }
    fclose(fp);
    printf("\n========== PROFIT / LOSS REPORT (ESTIMATED) ==========\n");
    if(!found) { printf("No Sales Records Found!\n"); return; }
    printf("Total Sales Revenue : %.2lf\n", totalRevenue);
    if(missingCost)
    {
        printf("Purchase cost data  : INCOMPLETE\n");
        printf("Estimated Cost      : %.2lf (only medicines with purchase records)\n", totalCost);
        printf("Profit/Loss          : Cannot be calculated accurately. Record purchase costs for all stock first.\n");
    }
    else
    {
        printf("Estimated Cost      : %.2lf\n", totalCost);
        printf("Estimated Profit/Loss: %.2lf\n", totalRevenue - totalCost);
    }
    printf("Note: This estimate uses weighted-average recorded purchase cost.\n");
}

// ========================================
// MANAGER MENU
// ========================================

void managerMenu()
{
    int choice;
    int stockChoice;

    while(1)
    {
        printf("\n========== MANAGER DASHBOARD ==========\n");
        printf("1. Adjust Stock\n");
        printf("2. Search Medicine\n");
        printf("3. Filter by Category\n");
        printf("4. Monitor Stock\n");
        printf("5. Manage Supplier Information\n");
        printf("6. Transaction History\n");
        printf("7. Log Out\n");

        printf("\nEnter your choice: ");

        if(scanf("%d", &choice) != 1)
        {
            while(getchar() != '\n') { }
            printf("\nInvalid Choice!\n");
            continue;
        }

        switch(choice)
        {
            case 1:
                printf("\n========== ADJUST STOCK ==========\n");
                printf("1. Add Medicine\n");
                printf("2. Delete Medicine\n");
                printf("3. Back\n");
                printf("\nEnter your choice: ");

                if(scanf("%d", &stockChoice) != 1)
                {
                    while(getchar() != '\n') { }
                    printf("\nInvalid Choice!\n");
                    break;
                }

                switch(stockChoice)
                {
                    case 1:
                        staffAddMedicine();
                        break;

                    case 2:
                        staffDeleteMedicine();
                        break;

                    case 3:
                        printf("\nReturning to Manager Dashboard...\n");
                        break;

                    default:
                        printf("\nInvalid Choice!\n");
                }
                break;

            case 2:
                staffSearchMedicine();
                break;

            case 3:
                staffFilterMedicine();
                break;

            case 4:
                managerMonitorStock();
                break;

            case 5:
                managerSupplier();
                break;

            case 6:
                managerTransactionHistory();
                break;

            case 7:
                printf("\nManager Logged Out Successfully!\n");
                return;

            default:
                printf("\nInvalid Choice!\n");
        }
    }
}
