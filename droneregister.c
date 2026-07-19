#include "droneconfig.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <conio.h>
#include <windows.h>
#include <wincrypt.h>
#include <ctype.h>

static struct dronebank *droneArray = NULL;
static struct flyapply *applyArray = NULL;
static int capacity = 10;
static int count = 0;
static SYSTEMTIME st;

static int ensure_storage(void) {
    const int max_users = 10000;
    if (count > max_users) {
        return 0;
    }

    if (count > capacity) {
        capacity = count + 6;
    }

    if (droneArray == NULL) {
        droneArray = malloc(capacity * sizeof *droneArray);
    } else {
        struct dronebank *tmp = realloc(droneArray, capacity * sizeof *tmp);
        if (tmp == NULL) {
            return 0;
        }
        droneArray = tmp;
    }

    if (applyArray == NULL) {
        applyArray = malloc(capacity * sizeof *applyArray);
    } else {
        struct flyapply *tmp = realloc(applyArray, capacity * sizeof *tmp);
        if (tmp == NULL) {
            return 0;
        }
        applyArray = tmp;
    }

    return droneArray != NULL && applyArray != NULL;
}

static void clear_input(void) {
    int ch;
    while ((ch = getchar()) != EOF && ch != '\n') {
        ;
    }
    clearerr(stdin);
}

static void read_line(char *buffer, size_t size) {
    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
        return;
    }
    size_t len = strcspn(buffer, "\n");
    if (buffer[len] == '\n') {
        buffer[len] = '\0';
    } else {
        clear_input();
    }
}

static void cleanup(void) {
    free(droneArray);
    droneArray = NULL;
    free(applyArray);
    applyArray = NULL;
}

static void clear_screen(void) {
    HANDLE hStdOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hStdOut == INVALID_HANDLE_VALUE) {
        return;
    }
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(hStdOut, &csbi)) {
        return;
    }
    DWORD cellCount = csbi.dwSize.X * csbi.dwSize.Y;
    COORD homeCoords = {0, 0};
    DWORD countWritten;
    FillConsoleOutputCharacterA(hStdOut, ' ', cellCount, homeCoords, &countWritten);
    FillConsoleOutputAttribute(hStdOut, csbi.wAttributes, cellCount, homeCoords, &countWritten);
    SetConsoleCursorPosition(hStdOut, homeCoords);
}

static void pause_console(void) {
    printf("Press any key to continue...\n");
    _getch();
}

static void hash_password(char dest[65], const char *password);

static int compare_drone_weight(const void *a, const void *b) {
    int ia = *(const int *)a;
    int ib = *(const int *)b;
    float wa = droneArray[ia].weight;
    float wb = droneArray[ib].weight;
    if (wa < wb) {
        return -1;
    }
    if (wa > wb) {
        return 1;
    }
    return 0;
}

static void input(int number) {
    char raw_password[20];

    printf("please enter your name\n");
    if (scanf("%24s", droneArray[number].name) != 1) {
        droneArray[number].name[0] = '\0';
        clear_input();
    }

    printf("enter your password\n");
    if (scanf("%19s", raw_password) != 1) {
        droneArray[number].password[0] = '\0';
        clear_input();
    } else {
        hash_password(droneArray[number].password, raw_password);
    }

    printf("enter your phonenumber\n");
    if (scanf("%11s", droneArray[number].phonenum) != 1) {
        droneArray[number].phonenum[0] = '\0';
        clear_input();
    }

    printf("your dronetype\n");
    if (scanf("%19s", droneArray[number].dronetype) != 1) {
        droneArray[number].dronetype[0] = '\0';
        clear_input();
    }

    printf("the weight of your drone\n");
    if (scanf("%f", &droneArray[number].weight) != 1) {
        droneArray[number].weight = 0.0f;
        clear_input();
    }

    GetSystemTime(&st);
    snprintf(droneArray[number].registertime, sizeof(droneArray[number].registertime),
        "%04d-%02d-%02d_%02d:%02d:%02d",
        (int)st.wYear, (int)st.wMonth, (int)st.wDay,
        (int)st.wHour, (int)st.wMinute, (int)st.wSecond);

    applyArray[number].dronetype[0] = '\0';
    applyArray[number].applytime[0] = '\0';
    applyArray[number].applyaddress[0] = '\0';
    applyArray[number].applyreason[0] = '\0';
    applyArray[number].logtime[0] = '\0';
    applyArray[number].certificate[0] = '\0';
    applyArray[number].passstatus = 0;
}

static void save(void) {
    FILE *fp = fopen("info.txt", "w");
    if (fp == NULL) {
        printf("file open failed\n");
        return;
    }

    fprintf(fp, "%d\n", count);
    for (int i = 0; i < count; ++i) {
        fprintf(fp, "%s %s %s %s %f %s\n",
                droneArray[i].name,
                droneArray[i].password,
                droneArray[i].phonenum,
                droneArray[i].dronetype,
                droneArray[i].weight,
                droneArray[i].registertime);
        if (applyArray[i].dronetype[0] == '\0') {
            fprintf(fp, "NONE\n");
        } else {
            fprintf(fp, "%s\n", applyArray[i].dronetype);
            fprintf(fp, "%s\n", applyArray[i].applytime);
            fprintf(fp, "%s\n", applyArray[i].applyaddress);
            fprintf(fp, "%s\n", applyArray[i].applyreason);
            fprintf(fp, "%s\n", applyArray[i].logtime);
            fprintf(fp, "%s\n", applyArray[i].certificate);
            fprintf(fp, "%hhu\n", applyArray[i].passstatus);
        }
    }

    fclose(fp);
}

static void strip_newline(char *line) {
    size_t len = strcspn(line, "\r\n");
    line[len] = '\0';
}

static void sha256_hash_string(const unsigned char digest[32], char output[65]) {
    static const char hex[] = "0123456789abcdef";
    for (int i = 0; i < 32; ++i) {
        output[i * 2] = hex[(digest[i] >> 4) & 0xF];
        output[i * 2 + 1] = hex[digest[i] & 0xF];
    }
    output[64] = '\0';
}

static int sha256_hash_text(const char *text, char output[65]) {
    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;
    unsigned char digest[32];
    DWORD digestSize = sizeof digest;

    if (!CryptAcquireContextA(&hProv, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) {
        return 0;
    }
    if (!CryptCreateHash(hProv, CALG_SHA_256, 0, 0, &hHash)) {
        CryptReleaseContext(hProv, 0);
        return 0;
    }
    if (!CryptHashData(hHash, (const BYTE *)text, (DWORD)strlen(text), 0)) {
        CryptDestroyHash(hHash);
        CryptReleaseContext(hProv, 0);
        return 0;
    }
    if (!CryptGetHashParam(hHash, HP_HASHVAL, digest, &digestSize, 0)) {
        CryptDestroyHash(hHash);
        CryptReleaseContext(hProv, 0);
        return 0;
    }
    sha256_hash_string(digest, output);
    CryptDestroyHash(hHash);
    CryptReleaseContext(hProv, 0);
    return 1;
}

static void hash_password(char dest[65], const char *password) {
    if (!sha256_hash_text(password, dest)) {
        dest[0] = '\0';
    }
}

void load(void) {
    FILE *fp = fopen("info.txt", "r");
    count = 0;
    capacity = 10;
    droneArray = NULL;
    applyArray = NULL;

    if (fp == NULL) {
        return;
    }

    char line[256];

    if (fgets(line, sizeof line, fp) == NULL || sscanf(line, "%d", &count) != 1 || count < 0) {
        count = 0;
    }
    if (count > capacity) {
        capacity = count + 6;
    }

    if (!ensure_storage()) {
        printf("Memory allocation failed!\n");
        fclose(fp);
        cleanup();
        exit(1);
    }

    for (int i = 0; i < count; ++i) {
        if (fgets(line, sizeof line, fp) == NULL) {
            count = i;
            break;
        }
        strip_newline(line);

        if (sscanf(line, "%24s %64s %11s %19s %f %39s",
                   droneArray[i].name,
                   droneArray[i].password,
                   droneArray[i].phonenum,
                   droneArray[i].dronetype,
                   &droneArray[i].weight,
                   droneArray[i].registertime) != 6) {
            count = i;
            break;
        }

        if (fgets(line, sizeof line, fp) == NULL) {
            count = i;
            break;
        }
        strip_newline(line);

        if (strcmp(line, "NONE") == 0) {
            applyArray[i].dronetype[0] = '\0';
            applyArray[i].applytime[0] = '\0';
            applyArray[i].applyaddress[0] = '\0';
            applyArray[i].applyreason[0] = '\0';
            applyArray[i].logtime[0] = '\0';
            applyArray[i].certificate[0] = '\0';
            applyArray[i].passstatus = 0;
            continue;
        }

        /* Multi-line format: current `line` already contains dronetype */
        strncpy(applyArray[i].dronetype, line, sizeof applyArray[i].dronetype - 1);
        applyArray[i].dronetype[sizeof applyArray[i].dronetype - 1] = '\0';
        if (fgets(applyArray[i].applytime, sizeof applyArray[i].applytime, fp) == NULL) {
            count = i;
            break;
        }
        strip_newline(applyArray[i].applytime);
        if (fgets(applyArray[i].applyaddress, sizeof applyArray[i].applyaddress, fp) == NULL) {
            count = i;
            break;
        }
        strip_newline(applyArray[i].applyaddress);
        if (fgets(applyArray[i].applyreason, sizeof applyArray[i].applyreason, fp) == NULL) {
            count = i;
            break;
        }
        strip_newline(applyArray[i].applyreason);
        if (fgets(applyArray[i].logtime, sizeof applyArray[i].logtime, fp) == NULL) {
            count = i;
            break;
        }
        strip_newline(applyArray[i].logtime);
        if (fgets(applyArray[i].certificate, sizeof applyArray[i].certificate, fp) == NULL) {
            count = i;
            break;
        }
        strip_newline(applyArray[i].certificate);
        if (fgets(line, sizeof line, fp) == NULL) {
            count = i;
            break;
        }
        strip_newline(line);
        if (sscanf(line, "%hhu", &applyArray[i].passstatus) != 1) {
            applyArray[i].passstatus = 0;
        }
    }

    if (count > 1) {
        int *indices = malloc(count * sizeof *indices);
        struct dronebank *sortedDrone = malloc(count * sizeof *sortedDrone);
        struct flyapply *sortedApply = malloc(count * sizeof *sortedApply);

        if (indices == NULL || sortedDrone == NULL || sortedApply == NULL) {
            fprintf(stderr, "Memory allocation failed during load sorting!\n");
            free(indices);
            free(sortedDrone);
            free(sortedApply);
            fclose(fp);
            cleanup();
            exit(1);
        }

        for (int i = 0; i < count; ++i) {
            indices[i] = i;
        }
        qsort(indices, count, sizeof *indices, compare_drone_weight);
        for (int i = 0; i < count; ++i) {
            sortedDrone[i] = droneArray[indices[i]];
            sortedApply[i] = applyArray[indices[i]];
        }
        memcpy(droneArray, sortedDrone, count * sizeof *droneArray);
        memcpy(applyArray, sortedApply, count * sizeof *applyArray);

        free(indices);
        free(sortedDrone);
        free(sortedApply);
    }

    fclose(fp);
    printf("file load success\n");
    pause_console();
    clear_screen();
}

static void insert_element(int number) {
    struct dronebank item = droneArray[number];
    struct flyapply applyItem = applyArray[number];
    int pos = number;

    while (pos > 0 && item.weight < droneArray[pos - 1].weight) {
        --pos;
    }

    if (pos < number) {
        memmove(&droneArray[pos + 1], &droneArray[pos],
                (size_t)(number - pos) * sizeof *droneArray);
        memmove(&applyArray[pos + 1], &applyArray[pos],
                (size_t)(number - pos) * sizeof *applyArray);
        droneArray[pos] = item;
        applyArray[pos] = applyItem;
    } else {
        droneArray[number] = item;
        applyArray[number] = applyItem;
    }
}

static void display(int number) {
    printf("username: %s\n", droneArray[number].name);
    printf("password: [protected]\n");
    printf("phonenumber: %s\n", droneArray[number].phonenum);
    printf("dronetype: %s\n", droneArray[number].dronetype);
    printf("weight: %f\n", droneArray[number].weight);
    printf("registertime: %s\n", droneArray[number].registertime);
    if (droneArray[number].weight >= 250) {
        printf("need special certificates CAAC\n");
    }
}

static void list(void) {
    for (int i = 0; i < count; ++i) {
        printf("%s\n", droneArray[i].name);
        printf("%s\n", droneArray[i].dronetype);
    }
    pause_console();
}

static void applydisplay(int number) {
    if (applyArray[number].dronetype[0] == '\0') {
        printf("No fly application history\n");
        return;
    }
    printf("applydronetype %s\n", applyArray[number].dronetype);
    printf("applytime %s\n", applyArray[number].applytime);
    printf("applyaddress %s\n", applyArray[number].applyaddress);
    printf("applyreason %s\n", applyArray[number].applyreason);
    printf("logtime %s\n", applyArray[number].logtime);
    printf("certificate %s\n", applyArray[number].certificate);
    if (applyArray[number].passstatus == 0) {
        printf("Approval pending\n");
    } else {
        printf("Approved\n");
    }
}

static void apply(int number) {
    printf("enter the dronetype you want to fly\n");
    if (scanf("%19s", applyArray[number].dronetype) != 1) {
        applyArray[number].dronetype[0] = '\0';
        clear_input();
    } else {
        clear_input();
    }
    printf("enter the apply address\n");
    read_line(applyArray[number].applyaddress, sizeof applyArray[number].applyaddress);
    printf("enter the apply reson\n");
    read_line(applyArray[number].applyreason, sizeof applyArray[number].applyreason);
    printf("enter the applytime\n");
    if (scanf("%19s", applyArray[number].applytime) != 1) {
        applyArray[number].applytime[0] = '\0';
        clear_input();
    }
    printf("enter you certificate\n");
    if (scanf("%19s", applyArray[number].certificate) != 1) {
        applyArray[number].certificate[0] = '\0';
        clear_input();
    }

    GetSystemTime(&st);
    snprintf(applyArray[number].logtime, sizeof(applyArray[number].logtime),
        "%04d-%02d-%02d_%02d:%02d:%02d",
        (int)st.wYear, (int)st.wMonth, (int)st.wDay,
        (int)st.wHour, (int)st.wMinute, (int)st.wSecond);
    applyArray[number].passstatus = 0;
}

static void registe(void) {
    ++count;
    if (!ensure_storage()) {
        printf("Memory allocation failed!\n");
        cleanup();
        exit(1);
    }
    input(count - 1);
    insert_element(count - 1);
    clear_screen();
    printf("register success\n");
    pause_console();
}

static int login(void) {
    char name[25];
    char password[20];
    char entered_hash[65];

    printf("please enter yourname\n");
    if (scanf("%24s", name) != 1) {
        name[0] = '\0';
        clear_input();
    }
    printf("enter the password\n");
    if (scanf("%19s", password) != 1) {
        password[0] = '\0';
        clear_input();
    }
    hash_password(entered_hash, password);

    for (int i = 0; i < count; ++i) {
        if (!strcmp(droneArray[i].name, name) && !strcmp(droneArray[i].password, entered_hash)) {
            display(i);
            printf("-------------------\n");
            printf("applyhistory\n");
            applydisplay(i);
            printf("-------------------\n");
            printf("apply for flying press 1\n");
            int c = _getch();
            if (isdigit((unsigned char)c)) {
                c -= '0';
            } else {
                c = -1;
            }
            if (c == 1) {
                apply(i);
                clear_screen();
                printf("please wait for approval\n");
                pause_console();
            }
            SecureZeroMemory(password, sizeof password);
            SecureZeroMemory(entered_hash, sizeof entered_hash);
            return 1;
        }
    }

    printf("error user or password\n");
    SecureZeroMemory(password, sizeof password);
    SecureZeroMemory(entered_hash, sizeof entered_hash);
    pause_console();
    return 0;
}

void menu(void) {
    printf("Welcome to drone assignment system\n");
    printf("1.Register\n");
    printf("2.Login\n");
    printf("3.List\n");
    printf("4.Exit\n");
    int c = _getch();
    if (isdigit((unsigned char)c)) {
        c -= '0';
    } else {
        c = -1;
    }
    switch (c) {
        case 1:
            registe();
            break;
        case 2:
            login();
            break;
        case 3:
            list();
            break;
        case 4:
            save();
            cleanup();
            printf("presented by Cr\n");
            pause_console();
            exit(0);
    }
}

int main(void) {
    load();
    while (1) {
        menu();
        clear_screen();
    }
    return 0;
}