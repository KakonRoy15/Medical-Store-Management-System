// Utility functions (password input, encryption, validation, text input, date parsing)
#include "common.h"
#include <conio.h>
#include "utils.h"

    //validatecontact
int validateContact(char contact[])
{
    int i, atCount = 0, atPosition = -1, dotPosition = -1;

    // Check Bangladesh phone number
    if(strlen(contact) == 11 &&
       contact[0] == '0' && contact[1] == '1')
    {
        for(i = 0; contact[i] != '\0'; i++)
        {
            if(!isdigit((unsigned char)contact[i]))
                return 0;
        }

        if(contact[2] >= '3' && contact[2] <= '9')
            return 1;
    }

    // Check Email
    for(i = 0; contact[i] != '\0'; i++)
    {
        if(contact[i] == '@')
        {
            atCount++;
            atPosition = i;
        }

        if(contact[i] == '.')
            dotPosition = i;

        if(isspace((unsigned char)contact[i]))
            return 0;
    }

    if(atCount != 1)
        return 0;

    if(atPosition <= 0)
        return 0;

    if(dotPosition <= atPosition + 1)
        return 0;

    if(contact[dotPosition + 1] == '\0')
        return 0;

    if(dotPosition == atPosition + 1)
        return 0;

    return 1;
}

// ========================================
// PASSWORD HIDE / SHOW
// ========================================

void getPassword(char prompt[], char password[], int size)
{
    int j;
    int i = 0, show = 0;
    char ch;
    printf("%s", prompt);
    while(1)
    {
        ch = getch();
        if(ch == '\r' || ch == '\n') break;
        else if(ch == '\b')
        {
            if(i > 0) { i--; password[i] = '\0'; printf("\b \b"); }
        }
        else if(ch == 0 || ch == 224) getch();
        else if(ch == 9)
        {
            show = !show;
            printf("\r%s", prompt);
            for(j = 0; j < i; j++) printf(show ? "%c" : "*", password[j]);
        }
        else if(ch >= 32 && ch <= 126 && i < size - 1)
        {
            password[i++] = ch; password[i] = '\0';
            printf(show ? "%c" : "*", ch);
        }
    }
    password[i] = '\0'; printf("\n");
}

// ========================================
// PASSWORD ENCRYPTION (XOR DEMO)
// ========================================

void encryptPassword(char password[], char encrypted[])
{
    char key[] = "MSMS_KEY_2026";
    int i;

    for(i = 0; password[i] != '\0'; i++)
    {
        unsigned char value =
            password[i] ^ key[i % (sizeof(key) - 1)];

        sprintf(encrypted + (i * 2), "%02X", value);
    }

    encrypted[i * 2] = '\0';
}

// ========================================
// PASSWORD DECRYPTION
// ========================================

void decryptPassword(char encrypted[], char password[])
{
    char key[] = "MSMS_KEY_2026";
    int i, j = 0;
    unsigned int value;

    for(i = 0; encrypted[i] != '\0'; i += 2)
    {
        if(encrypted[i + 1] == '\0')
            break;

        sscanf(encrypted + i, "%2X", &value);

        password[j] =
            (char)(value ^ key[j % (sizeof(key) - 1)]);

        j++;
    }

    password[j] = '\0';
}

// Check whether a field appears to be hex-encoded
int isHexEncoded(char text[])
{
    int i, len = strlen(text);

    if(len == 0 || len % 2 != 0)
        return 0;

    for(i = 0; i < len; i++)
    {
        if(!isxdigit((unsigned char)text[i]))
            return 0;
    }

    return 1;
}

// Parse DD-MM-YYYY safely for expiry alerts.
int parseMedicineDate(const char date[], struct tm *result)
{
    int day, month, year;
    struct tm value;
    if(sscanf(date, "%d-%d-%d", &day, &month, &year) != 3)
        return 0;
    if(year < 1900 || month < 1 || month > 12 || day < 1 || day > 31)
        return 0;
    memset(&value, 0, sizeof(value));
    value.tm_mday = day;
    value.tm_mon = month - 1;
    value.tm_year = year - 1900;
    value.tm_isdst = -1;
    if(mktime(&value) == (time_t)-1)
        return 0;
    if(value.tm_mday != day || value.tm_mon != month - 1 || value.tm_year != year - 1900)
        return 0;
    *result = value;
    return 1;
}

// ========================================
// MEDICINE CSV / STAFF OPERATIONS
// ========================================

int sameText(char a[], char b[])
{
    while(*a && *b)
    {
        if(tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++; b++;
    }
    return *a == '\0' && *b == '\0';
}

void readTextInput(char prompt[], char output[], int size)
{
    int ch;
    printf("%s", prompt);

    // Consume a pending newline left by scanf, but do not discard user input
    // when two text prompts are called consecutively.
    do
    {
        ch = getchar();
    } while(ch == ' ' || ch == '\t');

    if(ch != '\n' && ch != EOF)
        ungetc(ch, stdin);

    if(fgets(output, size, stdin) == NULL)
        output[0] = '\0';
    output[strcspn(output, "\n")] = '\0';
}
