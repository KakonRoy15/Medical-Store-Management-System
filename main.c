// MEDICAL STORE MANAGEMENT SYSTEM - entry point
#include "common.h"
#include "user.h"
#include "admin.h"
#include "manager.h"
#include "staff.h"

// ========================================
// MAIN
// ========================================

int main()
{
    int choice;
    char username[30], role[20];

    srand((unsigned int)time(NULL));
    migratePassKeysToEncryptedCSV();

    while(1)
    {
        printf("\n========================================\n");
        printf("     MEDICAL STORE MANAGEMENT SYSTEM\n");
        printf("========================================\n");
        printf("1. Registration\n");
        printf("2. Login\n");
        printf("3. Exit\n");

        printf("\nEnter your choice: ");
        scanf("%d", &choice);

        switch(choice)
        {
            case 1:
                registrationMenu();
                break;

            case 2:
                if(loginUser(username, role))
                {
                    printf("\nLogin Successful!\n");
                    printf("Welcome, %s\n", username);
                    printf("Role: %s\n", role);

                    if(strcmp(role, "Admin") == 0)
                        adminMenu();
                    else if(strcmp(role, "Manager") == 0)
                        managerMenu();
                    else if(strcmp(role, "Staff") == 0)
                        staffMenu();
                }
                break;

            case 3:
                printf("\nThank you for using our system!\n");
                return 0;

            default:
                printf("\nInvalid Choice!\n");
        }
    }

    return 0;
}
