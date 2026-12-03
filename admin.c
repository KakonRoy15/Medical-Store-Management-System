// Admin dashboard functions
#include "common.h"
#include "admin.h"
#include "user.h"
#include "manager.h"

// ========================================
// ADMIN MENU
// ========================================

void adminMenu()
{
    int choice;
    while(1)
    {
        printf("\n========== ADMIN DASHBOARD ==========\n");
        printf("1. Manage User Accounts\n");
        printf("2. Manage Supplier\n");
        printf("3. Transaction History\n");
        printf("4. Log Out\n");
        printf("\nEnter your choice: ");
        if(scanf("%d", &choice) != 1)
        {
            while(getchar() != '\n') { }
            printf("\nInvalid Choice!\n");
            continue;
        }
        switch(choice)
        {
            case 1: adminManageUsers(); break;
            case 2: adminManageSuppliers(); break;
            case 3: managerTransactionHistory(); break;
            case 4: printf("\nAdmin Logged Out Successfully!\n"); return;
            default: printf("\nInvalid Choice!\n");
        }
    }
}

void adminManageUsers()
{
    int choice;
    while(1)
    {
        printf("\n========== MANAGE USER ACCOUNTS ==========\n");
        printf("1. View Members\n2. Delete Member\n3. Back\n");
        printf("\nEnter your choice: ");
        if(scanf("%d", &choice) != 1)
        {
            while(getchar() != '\n') { }
            printf("\nInvalid Choice!\n");
            continue;
        }
        if(choice == 1) adminViewMembers();
        else if(choice == 2) adminDeleteMember();
        else if(choice == 3) return;
        else printf("\nInvalid Choice!\n");
    }
}

void adminViewMembers()
{
    struct User users[500], u;
    FILE *fp = fopen(CSV_FILE, "r");
    int count = 0, i, selected;
    if(fp == NULL) { printf("\nNo Member Records Found!\n"); return; }
    while(readUser(fp, &u) && count < 500)
        if(strcmp(u.role, "Manager") == 0 || strcmp(u.role, "Staff") == 0) users[count++] = u;
    fclose(fp);
    if(count == 0) { printf("\nNo Manager or Staff Members Found!\n"); return; }
    printf("\n========== MEMBER LIST ==========\n");
    for(i = 0; i < count; i++) printf("%d. %s (%s)\n", i + 1, users[i].username, users[i].role);
    printf("0. Back\nSelect a member number to view details: ");
    if(scanf("%d", &selected) != 1) { while(getchar() != '\n') { } printf("\nInvalid Choice!\n"); return; }
    if(selected == 0) return;
    if(selected < 1 || selected > count) { printf("\nInvalid Member Number!\n"); return; }
    u = users[selected - 1];
    printf("\n========== MEMBER INFORMATION ==========\n");
    printf("Username : %s\nRole     : %s\nContact  : %s\nPass Key : %s\nPassword : %s\n",
           u.username, u.role, u.contact, u.passkey, u.password);
}

void adminDeleteMember()
{
    struct User users[500], u;
    FILE *fp, *temp;
    int count = 0, i, selected, confirm, deleted = 0;
    fp = fopen(CSV_FILE, "r");
    if(fp == NULL) { printf("\nNo Member Records Found!\n"); return; }
    while(readUser(fp, &u) && count < 500)
        if(strcmp(u.role, "Manager") == 0 || strcmp(u.role, "Staff") == 0) users[count++] = u;
    fclose(fp);
    if(count == 0) { printf("\nNo Members Found!\n"); return; }
    printf("\n========== MEMBER LIST ==========\n");
    for(i = 0; i < count; i++) printf("%d. %s (%s)\n", i + 1, users[i].username, users[i].role);
    printf("0. Back\nSelect a member number to delete: ");
    if(scanf("%d", &selected) != 1) { while(getchar() != '\n') { } printf("\nInvalid Choice!\n"); return; }
    if(selected == 0) return;
    if(selected < 1 || selected > count) { printf("\nInvalid Member Number!\n"); return; }
    printf("Delete %s? (1=Yes, 0=No): ", users[selected - 1].username);
    if(scanf("%d", &confirm) != 1 || confirm != 1) { while(getchar() != '\n') { } printf("\nDeletion Cancelled.\n"); return; }
    fp = fopen(CSV_FILE, "r"); temp = fopen(TEMP_FILE, "w");
    if(fp == NULL || temp == NULL) { if(fp) fclose(fp); if(temp) fclose(temp); printf("\nUnable to open files for deleting member.\n"); return; }
    writeCSVHeader(temp);
    while(readUser(fp, &u))
    {
        if(strcmp(u.username, users[selected - 1].username) == 0 && strcmp(u.role, users[selected - 1].role) == 0) { deleted = 1; continue; }
        writeUser(temp, u);
    }
    fclose(fp); fclose(temp);
    if(deleted)
    {
        if(remove(CSV_FILE) == 0 && rename(TEMP_FILE, CSV_FILE) == 0) printf("\nMember Deleted Successfully!\n");
        else printf("\nCould not replace user file. Temp file retained.\n");
    }
    else { remove(TEMP_FILE); printf("\nMember Not Found!\n"); }
}

void adminManageSuppliers()
{
    int choice;
    while(1)
    {
        printf("\n========== MANAGE SUPPLIER ==========\n");
        printf("1. View Supplier\n2. Delete Supplier\n3. Back\n");
        printf("\nEnter your choice: ");
        if(scanf("%d", &choice) != 1) { while(getchar() != '\n') { } printf("\nInvalid Choice!\n"); continue; }
        if(choice == 1) adminViewSupplierDetails();
        else if(choice == 2) adminDeleteSupplier();
        else if(choice == 3) return;
        else printf("\nInvalid Choice!\n");
    }
}

void adminViewSupplierDetails()
{
    char line[500], names[200][100], contacts[200][100], addresses[200][200];
    char name[100], contact[100], address[200];
    FILE *fp = fopen("suppliers.csv", "r");
    int count = 0, selected, i;
    if(fp == NULL) { printf("\nNo Supplier Records Found!\n"); return; }
    while(fgets(line, sizeof(line), fp) && count < 200)
        if(sscanf(line, "%99[^,],%99[^,],%199[^\n]", name, contact, address) == 3 && strcmp(name, "Name") != 0)
        { strcpy(names[count], name); strcpy(contacts[count], contact); strcpy(addresses[count], address); count++; }
    fclose(fp);
    if(count == 0) { printf("\nNo Supplier Records Found!\n"); return; }
    printf("\n========== SUPPLIER LIST ==========\n");
    for(i = 0; i < count; i++) printf("%d. %s\n", i + 1, names[i]);
    printf("0. Back\nSelect a supplier number to view details: ");
    if(scanf("%d", &selected) != 1) { while(getchar() != '\n') { } printf("\nInvalid Choice!\n"); return; }
    if(selected == 0) return;
    if(selected < 1 || selected > count) { printf("\nInvalid Supplier Number!\n"); return; }
    printf("\n========== SUPPLIER INFORMATION ==========\nSupplier Name : %s\nContact       : %s\nAddress       : %s\n",
           names[selected - 1], contacts[selected - 1], addresses[selected - 1]);
}

void adminDeleteSupplier()
{
    char line[500], names[200][100], contacts[200][100], addresses[200][200];
    char name[100], contact[100], address[200];
    FILE *fp, *temp;
    int count = 0, selected, i, confirm, deleted = 0;
    fp = fopen("suppliers.csv", "r");
    if(fp == NULL) { printf("\nNo Supplier Records Found!\n"); return; }
    while(fgets(line, sizeof(line), fp) && count < 200)
        if(sscanf(line, "%99[^,],%99[^,],%199[^\n]", name, contact, address) == 3 && strcmp(name, "Name") != 0)
        { strcpy(names[count], name); strcpy(contacts[count], contact); strcpy(addresses[count], address); count++; }
    fclose(fp);
    if(count == 0) { printf("\nNo Supplier Records Found!\n"); return; }
    printf("\n========== SUPPLIER LIST ==========\n");
    for(i = 0; i < count; i++) printf("%d. %s\n", i + 1, names[i]);
    printf("0. Back\nSelect a supplier number to delete: ");
    if(scanf("%d", &selected) != 1) { while(getchar() != '\n') { } printf("\nInvalid Choice!\n"); return; }
    if(selected == 0) return;
    if(selected < 1 || selected > count) { printf("\nInvalid Supplier Number!\n"); return; }
    printf("Delete %s? (1=Yes, 0=No): ", names[selected - 1]);
    if(scanf("%d", &confirm) != 1 || confirm != 1) { while(getchar() != '\n') { } printf("\nDeletion Cancelled.\n"); return; }
    fp = fopen("suppliers.csv", "r"); temp = fopen("suppliers_temp.csv", "w");
    if(fp == NULL || temp == NULL) { if(fp) fclose(fp); if(temp) fclose(temp); printf("\nUnable to open files for deleting supplier.\n"); return; }
    while(fgets(line, sizeof(line), fp))
    {
        if(sscanf(line, "%99[^,],%99[^,],%199[^\n]", name, contact, address) == 3)
        {
            if(strcmp(name, "Name") == 0) { fputs(line, temp); continue; }
            if(strcmp(name, names[selected - 1]) == 0 && strcmp(contact, contacts[selected - 1]) == 0 && strcmp(address, addresses[selected - 1]) == 0) { deleted = 1; continue; }
            fprintf(temp, "%s,%s,%s\n", name, contact, address);
        }
        else fputs(line, temp);
    }
    fclose(fp); fclose(temp);
    if(deleted)
    {
        if(remove("suppliers.csv") == 0 && rename("suppliers_temp.csv", "suppliers.csv") == 0) printf("\nSupplier Deleted Successfully!\n");
        else printf("\nCould not replace supplier file. Temp file retained.\n");
    }
    else { remove("suppliers_temp.csv"); printf("\nSupplier Not Found!\n"); }
}
