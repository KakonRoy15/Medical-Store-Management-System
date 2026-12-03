// User accounts: CSV storage, registration, login, password recovery
#include "common.h"
#include "user.h"
#include "utils.h"

// ========================================
// CSV HEADER
// ========================================

void writeCSVHeader(FILE *fp)
{
    fprintf(fp, "Username,EncryptedPassword,Role,Contact,EncryptedPassKey\n");
}

// ========================================
// READ USER FROM CSV
// ========================================

int readUser(FILE *fp, struct User *u)
{
    char line[500], encrypted[200], encryptedPasskey[200];
    while(fgets(line, sizeof(line), fp))
    {
        if(sscanf(line, "%29[^,],%199[^,],%19[^,],%99[^,],%199[^\n]",
                  u->username, encrypted, u->role, u->contact, encryptedPasskey) == 5)
        {
            if(strcmp(u->username, "Username") == 0) continue;
            decryptPassword(encrypted, u->password);

            /* New encrypted pass keys use the ENC: marker.
               Unmarked records are handled as legacy records. */
            if(strncmp(encryptedPasskey, "ENC:", 4) == 0)
                decryptPassword(encryptedPasskey + 4, u->passkey);
            else if(isHexEncoded(encryptedPasskey))
                decryptPassword(encryptedPasskey, u->passkey); /* old encrypted format */
            else
                strcpy(u->passkey, encryptedPasskey); /* legacy plain text */

            return 1;
        }
    }
    return 0;
}

// ========================================
// WRITE USER TO CSV
// ========================================

void writeUser(FILE *fp, struct User u)
{
    char encrypted[200], encryptedPasskey[200];
    encryptPassword(u.password, encrypted);
    encryptPassword(u.passkey, encryptedPasskey);
    /* Prefix makes the encrypted pass-key format unambiguous. */
    fprintf(fp, "%s,%s,%s,%s,ENC:%s\n", u.username, encrypted, u.role, u.contact, encryptedPasskey);
}

/* Convert all existing pass keys (plain text or old encrypted format)
   to the marked encrypted format whenever the program starts. */
void migratePassKeysToEncryptedCSV(void)
{
    FILE *source, *temp;
    struct User u;
    const char migrationFile[] = "users_migration.tmp";

    source = fopen(CSV_FILE, "r");
    if(source == NULL)
        return;

    temp = fopen(migrationFile, "w");
    if(temp == NULL)
    {
        fclose(source);
        return;
    }

    writeCSVHeader(temp);
    while(readUser(source, &u))
        writeUser(temp, u);

    fclose(source);
    fclose(temp);

    if(remove(CSV_FILE) == 0)
        rename(migrationFile, CSV_FILE);
    else
        remove(migrationFile);
}

// ========================================
// REGISTRATION MENU
// ========================================

void registrationMenu()
{
    int choice;
    while(1)
    {
        printf("\n========== REGISTRATION ==========\n");
        printf("1. Register as Manager\n");
        printf("2. Register as Staff\n");
        printf("3. Back\n");
        printf("\nEnter your choice: "); scanf("%d", &choice);
        switch(choice)
        {
            case 1: registerUser("Manager"); break;
            case 2: registerUser("Staff"); break;
            case 3: return;
            default: printf("\nInvalid Choice!\n");
        }
    }
}

// ========================================
// PASSWORD VALIDATION
// ========================================

int validatePassword(char password[])
{
    int i;
    int upper = 0, lower = 0, digit = 0, special = 0;

    if(strlen(password) < 6)
        return 0;

    for(i = 0; password[i] != '\0'; i++)
    {
        if(isupper((unsigned char)password[i]))
            upper = 1;

        else if(islower((unsigned char)password[i]))
            lower = 1;

        else if(isdigit((unsigned char)password[i]))
            digit = 1;

        else
            special = 1;
    }

    return upper && lower && digit && special;
}

// ========================================
// CHECK USERNAME
// ========================================

int userExists(char username[])
{
    struct User u;
    FILE *fp = fopen(CSV_FILE, "r");

    if(fp == NULL)
        return 0;

    while(readUser(fp, &u))
    {
        if(strcmp(username, u.username) == 0)
        {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

// ========================================
// USER REGISTRATION
// ========================================

void registerUser(char role[])
{
    int i;
    struct User u;
    FILE *fp;

    char confirmPassword[100];
    int otp, enteredOTP, verified = 0;

    printf("\n========== %s REGISTRATION ==========\n", role);

    // Username
    printf("Enter Username: ");
    scanf("%29s", u.username);

    if(userExists(u.username))
    {
        printf("\nUsername Already Exists!\n");
        return;
    }

    // Password
    printf("\nPassword Requirements:\n");
    printf("- At least 6 characters\n");
    printf("- Uppercase letter\n");
    printf("- Lowercase letter\n");
    printf("- Number\n");
    printf("- Special character\n\n");

    do
    {
        getPassword("Create Password: ", u.password, sizeof(u.password));

        if(!validatePassword(u.password))
            printf("\nInvalid Password! Please follow the requirements.\n");

    } while(!validatePassword(u.password));

    // Confirm Password
    do
    {
        getPassword("Confirm Password: ",
                   confirmPassword, sizeof(confirmPassword));

        if(strcmp(u.password, confirmPassword) != 0)
            printf("\nPasswords do not match! Try again.\n");

    } while(strcmp(u.password, confirmPassword) != 0);

    // Contact

do
{
    printf("Enter Email or Phone Number: ");
    scanf("%99s", u.contact);

    if(!validateContact(u.contact))
    {
        printf("\nInvalid Email or Phone Number!\n");
        printf("Enter a valid email or 11-digit BD phone number.\n");
    }

} while(!validateContact(u.contact));


    // Pass Key
    getPassword("Enter Pass Key (for password recovery): ",
                u.passkey, sizeof(u.passkey));

    strcpy(u.role, role);

    // OTP Demo
    otp = rand() % 900000 + 100000;

    printf("\nVerification code sent to: %s\n", u.contact);
    printf("[DEMO] Your Verification Code is: %d\n", otp);

    for(i = 1; i <= 3; i++)
    {
        printf("Enter Verification Code: ");
        scanf("%d", &enteredOTP);

        if(enteredOTP == otp)
        {
            verified = 1;
            break;
        }
        else
        {
            printf("\nWrong Verification Code!\n");
            printf("Remaining Attempts: %d\n", 3 - i);
        }
    }

    if(!verified)
    {
        printf("\nVerification Failed! Registration Cancelled.\n");
        return;
    }

    // Save in CSV
    fp = fopen(CSV_FILE, "a");

    if(fp == NULL)
    {
        printf("\nFile Opening Error!\n");
        return;
    }

    // Add header if file is empty
    if(ftell(fp) == 0)
        writeCSVHeader(fp);

    writeUser(fp, u);

    fclose(fp);

    printf("\n====================================\n");
    printf("     REGISTRATION SUCCESSFUL!\n");
    printf("====================================\n");
    printf("Username: %s\n", u.username);
    printf("Role: %s\n", u.role);
}

// ========================================
// LOGIN
// ========================================

int loginUser(char username[], char role[])
{
    int roleChoice, choice, attempts;
    char selectedRole[20], password[100], pin[20];
    struct User u;
    while(1)
    {
        printf("\n========== LOGIN ROLE ==========\n");
        printf("1. Login as Admin\n2. Login as Manager\n3. Login as Staff\n4. Back\n");
        printf("Enter choice: "); scanf("%d", &roleChoice);
        if(roleChoice == 4) return 0;
        if(roleChoice == 1)
        {
            attempts = 0;
            while(attempts < 3)
            {
                getPassword("Enter Admin PIN: ", pin, sizeof(pin));
                if(strcmp(pin, ADMIN_PIN) == 0) { strcpy(username, "Admin"); strcpy(role, "Admin"); return 1; }
                attempts++; printf("\nWrong Admin PIN!\nRemaining Attempts: %d\n", 3-attempts);
            }
            printf("\nMaximum Admin PIN Attempts Exceeded!\n"); continue;
        }
        else if(roleChoice == 2) strcpy(selectedRole, "Manager");
        else if(roleChoice == 3) strcpy(selectedRole, "Staff");
        else { printf("\nInvalid Choice!\n"); continue; }
        while(1)
        {
            printf("\n========== %s LOGIN ==========\n1. Login\n2. Forgot Password\n3. Back\n", selectedRole);
            printf("Enter choice: "); scanf("%d", &choice);
            if(choice == 3) break;
            if(choice == 2) { recoverPassword(selectedRole); continue; }
            if(choice != 1) { printf("\nInvalid Choice!\n"); continue; }
            attempts = 0;
            while(attempts < 3)
            {
                printf("\nEnter Username: "); scanf("%29s", username);
                getPassword("Enter Password: ", password, sizeof(password));
                FILE *fp = fopen(CSV_FILE, "r");
                if(fp == NULL) { printf("\nNo Registered Users Found!\n"); return 0; }
                while(readUser(fp, &u))
                    if(strcmp(username,u.username)==0 && strcmp(password,u.password)==0 && strcmp(selectedRole,u.role)==0)
                    { strcpy(role,u.role); fclose(fp); return 1; }
                fclose(fp); attempts++; printf("\nInvalid Username, Password or Role!\nRemaining Attempts: %d\n",3-attempts);
            }
            printf("\n====================================\nMaximum Login Attempts Exceeded!\n1. Forgot Password\n2. Back to Login Menu\n====================================\nEnter choice: ");
            scanf("%d", &choice); if(choice == 1) recoverPassword(selectedRole); break;
        }
    }
}

// ========================================
// FORGOT PASSWORD
// ========================================

void recoverPassword(char selectedRole[])
{
    int i;
    struct User u;
    char username[30], enteredPasskey[100];
    char newPassword[100], confirmPassword[100];
    int choice, otp, enteredOTP, found = 0, verified = 0;

    FILE *fp = fopen(CSV_FILE, "r");
    FILE *temp = fopen(TEMP_FILE, "w");

    if(fp == NULL || temp == NULL)
    {
        if(fp != NULL)
            fclose(fp);

        if(temp != NULL)
            fclose(temp);

        printf("\nFile Error!\n");
        return;
    }

    writeCSVHeader(temp);

    printf("\n========== FORGOT PASSWORD ==========\n");
    printf("1. Recover Using Pass Key\n");
    printf("2. Recover Using Email/Phone OTP\n");
    printf("3. Back\n");

    printf("Enter choice: ");
    scanf("%d", &choice);

    if(choice == 3)
    {
        fclose(fp);
        fclose(temp);
        remove(TEMP_FILE);
        return;
    }

    printf("\nEnter Username: ");
    scanf("%29s", username);

    if(choice == 1)
    {
        getPassword("Enter Pass Key: ",
                   enteredPasskey, sizeof(enteredPasskey));
    }
    else if(choice != 2)
    {
        printf("\nInvalid Choice!\n");
        fclose(fp);
        fclose(temp);
        remove(TEMP_FILE);
        return;
    }

    while(readUser(fp, &u))
    {
        if(strcmp(username, u.username) == 0 &&
           strcmp(selectedRole, u.role) == 0)
        {
            if(choice == 1 &&
               strcmp(enteredPasskey, u.passkey) == 0)
            {
                found = 1;
                verified = 1;
            }

            else if(choice == 2)
            {
                found = 1;

                otp = rand() % 900000 + 100000;

                printf("\nOTP sent to registered contact: %s\n",
                       u.contact);
                printf("[DEMO] Verification Code: %d\n", otp);

                for(i = 1; i <= 3; i++)
                {
                    printf("Enter OTP: ");
                    scanf("%d", &enteredOTP);

                    if(enteredOTP == otp)
                    {
                        verified = 1;
                        break;
                    }
                    else
                    {
                        printf("\nWrong OTP!\n");
                        printf("Remaining Attempts: %d\n", 3 - i);
                    }
                }
            }

            if(verified)
            {

                printf("\nPassword Requirements:\n");
                printf("- At least 6 characters\n");
                printf("- Uppercase letter\n");
                printf("- Lowercase letter\n");
                printf("- Number\n");
                printf("- Special character\n\n");

                do
                {
                    getPassword("Enter New Password: ",
                               newPassword, sizeof(newPassword));

                    if(!validatePassword(newPassword))
                        printf("\nInvalid Password! Please follow the requirements.\n");

                } while(!validatePassword(newPassword));

                do
                {
                    getPassword("Confirm New Password: ",
                               confirmPassword, sizeof(confirmPassword));

                    if(strcmp(newPassword, confirmPassword) != 0)
                        printf("\nPasswords do not match!\n");

                } while(strcmp(newPassword, confirmPassword) != 0);

                strcpy(u.password, newPassword);

                printf("\nPassword Reset Successful!\n");
            }
            else if(found)
            {
                printf("\nVerification Failed!\n");
            }
        }

        writeUser(temp, u);
    }

    fclose(fp);
    fclose(temp);

    if(found && verified)
    {
        remove(CSV_FILE);
        rename(TEMP_FILE, CSV_FILE);
    }
    else
    {
        remove(TEMP_FILE);

        if(!found)
            printf("\nUsername or Role Not Found!\n");
    }
}
