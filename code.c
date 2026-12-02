#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <conio.h>

#define ADMIN 1
#define CAR_OWNER 2
#define GUARD 3
#define FILE_NAME "users.csv"
#define TEMP_FILE "temp.csv"
#define PARKING_FILE "parking.txt"
#define TOTAL_SLOTS 15

#define RATE_BUS 50
#define RATE_CAR 30
#define RATE_BIKE 15
#define MAX_ATTEMPTS 3
#define ADMIN_PASSWORD "Admin@123456"
#define ADMIN_CODE "DIU2026"

struct User{
    char name[50];
    char email[60];
    char password[50];
    int role;
    int secQ;     
    char secA[50]; 
};
struct Vehicle{
    int slot;
    char token[20];
    char type[20];
    char number[100];
    char owner[50];
    char email[60];
    char phone[20];
    char parkTime[30];
    time_t parkedAt;   
    int paid;           
    char payMethod[20];
    struct Vehicle *next;
};
struct Vehicle *head = NULL;
struct User currentUser;
int nextToken = 1001;
const char *securityQuestions[3] = {
    "What is your favourite color?",
    "What is your pet's name?",
    "What is your birth city?"};

/* ---------- BASIC INPUT FUNCTIONS ---------- */

void inputLine(char text[], int size){
    int c;
    if (fgets(text, size, stdin) == NULL){
        printf("\nInput error.\n");
        exit(0);
    }
    text[strcspn(text, "\n")] = '\0';
    /* Remove extra characters if the input was longer than the array. */
    if ((int)strlen(text) == size - 1){
        while ((c = getchar()) != '\n' && c != EOF)
        {
        }
    }
}
void inputWord(char text[], int size){
    while (1){
        inputLine(text, size);
        if (text[0] == '\0') {
            printf("Input cannot be empty. Try again: ");
        }
        else if (strchr(text, ' ') != NULL){
            printf("Spaces are not allowed. Try again: ");
        }
        else
        {
            return;
        }
    }
}
int inputNumber(void){
    char text[50];
    char extra;
    int number;
    inputLine(text, sizeof(text));
    if (sscanf(text, "%d %c", &number, &extra) == 1)
        return number;
    return -1;
}
/* ---------- HELPER FUNCTIONS ---------- */
void toLowerStr(char s[]){
    int i;
    for (i = 0; s[i] != '\0'; i++)
        s[i] = (char)tolower((unsigned char)s[i]);
}
int sameText(char a[], char b[]){
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0'){
        if (tolower((unsigned char)a[i]) !=
            tolower((unsigned char)b[i]))
            return 0;
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}
void removePipe(char text[]){
    int i;
    for (i = 0; text[i] != '\0'; i++){
        if (text[i] == '|')
            text[i] = '-';
    }
}
void showRoleName(int role){
    if (role == ADMIN)
        printf("ADMIN");
    else if (role == CAR_OWNER)
        printf("CAR OWNER");
    else if (role == GUARD)
        printf("GUARD");
}
int validEmail(char email[]){
    char *at;
    char domain[30];
    if (strchr(email, ',') != NULL) /* comma CSV bhenge dibe */
        return 0;
    at = strchr(email, '@');
    if (at == NULL || at == email)
        return 0;
    if (strchr(at + 1, '@') != NULL)
        return 0;
    if (strlen(at + 1) >= sizeof(domain))
        return 0;
    strcpy(domain, at + 1);
    if (strcmp(domain, "diu.edu") == 0 ||
        strcmp(domain, "diu.edu.bd") == 0 ||
        strcmp(domain, "gmail.com") == 0)
    {
        return 1;
    }
    return 0;
}

int validPassword(char password[]){
    int i;
    int digits = 0;
    int special = 0;
    for (i = 0; password[i] != '\0'; i++){
        if (isdigit((unsigned char)password[i]))
            digits++;
        else if (ispunct((unsigned char)password[i]))
            special++;
    }
    if (digits >= 6 && special >= 1)
        return 1;
    return 0;
}

/* ---------- Encryption (hash) ---------- */

/* Text ke 16 character er hex code e convert kore (FNV-1a hash + secret salt).
   Hash ke ulta kore original password pawa jay na. */
void encrypt(const char text[], char out[]){
    const char *salt = "DIU_PARKING_2026";
    unsigned long long h = 14695981039346656037ULL;
    int i;
    for (i = 0; salt[i] != '\0'; i++){
        h ^= (unsigned char)salt[i];
        h *= 1099511628211ULL;
    }
    for (i = 0; text[i] != '\0'; i++){
        h ^= (unsigned char)text[i];
        h *= 1099511628211ULL;
    }
    sprintf(out, "%016llx", h);
}
/* ---------- Password input (hidden / show) ---------- */

/* User ke jiggesh kore: typing er somoy password dekhabe naki *** dekhabe */
int askShow(void){
    char text[20];
    printf("Show password while typing? (y/n): ");
    inputWord(text, sizeof(text));
    return (text[0] == 'y' || text[0] == 'Y');
}
/* show = 1 hole character dekhay, show = 0 hole * dekhay */
void getPassword(const char prompt[], char pass[], int show){
    int i = 0;
    char ch;
    printf("%s", prompt);
    while (1){
        ch = (char)getch();
        if (ch == '\r' || ch == '\n') /* Enter */
            break;
        if (ch == '\b') /* Backspace */{
            if (i > 0){
                i--;
                printf("\b \b");
            }
        }
        else if (i < 49 && ch >= 32 && ch <= 126){
            pass[i++] = ch;
            putchar(show ? ch : '*');
        }
    }
    pass[i] = '\0';
    printf("\n");
}
/* ---------- CSV file functions ---------- */

/* File na thakle header shoho notun CSV file banay */
void createFileIfNeeded(void){
    FILE *fp = fopen(FILE_NAME, "r");
    if (fp != NULL){
        fclose(fp);
        return;
    }
    fp = fopen(FILE_NAME, "w");
    if (fp != NULL){
        fprintf(fp, "name,email,password,role,secQ,secAnswer\n");
        fclose(fp);
    }
}
/* Read one user record from CSV. Header line ta skip hoye jay */
int readUser(FILE *fp, struct User *u){
    char line[300];
    while (fgets(line, sizeof(line), fp) != NULL){
        if (sscanf(line, "%49[^,],%59[^,],%49[^,],%d,%d,%49[^,\n]",
                   u->name, u->email, u->password,
                   &u->role, &u->secQ, u->secA) == 6)
            return 1;
    }
    return 0;
}
/* Write one user record to CSV (comma diye alada kore) */
void writeUser(FILE *fp, struct User *u){
    fprintf(fp, "%s,%s,%s,%d,%d,%s\n",
            u->name, u->email, u->password,
            u->role, u->secQ, u->secA);
}
int emailExists(char email[]){
    FILE *fp;
    struct User user;
    fp = fopen(FILE_NAME, "r");
    if (fp == NULL)
        return 0;
    while (readUser(fp, &user)){
        if (strcmp(user.email, email) == 0)
        {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}
/* Find a user by email + role. Returns 1 if found */
int findUser(char email[], int role, struct User *result){
    FILE *fp;
    struct User user;
    fp = fopen(FILE_NAME, "r");
    if (fp == NULL)
        return 0;
    while (readUser(fp, &user)){
        if (strcmp(user.email, email) == 0 && user.role == role)
        {
            *result = user;
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}
/* Update password of a user in the file (newPassword plain text, ekhane encrypt hobe) */
int updatePassword(char email[], char newPassword[]){
    FILE *fp, *temp;
    struct User user;
    char hashed[50];
    fp = fopen(FILE_NAME, "r");
    temp = fopen(TEMP_FILE, "w");
    if (fp == NULL || temp == NULL){
        if (fp)
            fclose(fp);
        if (temp)
            fclose(temp);
        return 0;
    }
    encrypt(newPassword, hashed);
    fprintf(temp, "name,email,password,role,secQ,secAnswer\n");
    while (readUser(fp, &user))
    {
        if (strcmp(user.email, email) == 0)
            strcpy(user.password, hashed);
        writeUser(temp, &user);
    }
    fclose(fp);
    fclose(temp);
    remove(FILE_NAME);
    if (rename(TEMP_FILE, FILE_NAME) != 0)
        return 0;
    return 1;
}

/* ---------- Registration (Car Owner & Guard only) ---------- */

int registration(int role){
    FILE *fp;
    struct User user;
    char plain[50];
    char confirm[50];
    char answer[50];
    int show;

    printf("\n========== REGISTRATION ==========\n");
    showRoleName(role);
    printf("\nEnter your name (one word): ");
    inputWord(user.name, sizeof(user.name));
    if (strchr(user.name, ',') != NULL)
    {
        printf("\nName cannot contain comma!\n");
        return 0;
    }
    printf("Enter your email: ");
    inputWord(user.email, sizeof(user.email));
    if (!validEmail(user.email))
    {
        printf("\nInvalid Email!");
        printf("\nUse diu.edu, diu.edu.bd or gmail.com email.\n");
        return 0;
    }
    if (emailExists(user.email)){
        printf("\nThis email is already registered!\n");
        return 0;
    }
    show = askShow();
    getPassword("Enter password: ", plain, show);
    if (!validPassword(plain)){
        printf("\nInvalid Password!");
        printf("\nPassword must contain at least:");
        printf("\n6 digits and 1 special symbol.\n");
        return 0;
    }
    /* Confirm password */
    getPassword("Confirm password: ", confirm, show);
    if (strcmp(plain, confirm) != 0)
    {
        printf("\nPasswords do not match!\n");
        return 0;
    }
    encrypt(plain, user.password); /* encrypted password store hobe */
    /* Security question */
    printf("\nChoose a security question:\n");
    printf("1. %s\n", securityQuestions[0]);
    printf("2. %s\n", securityQuestions[1]);
    printf("3. %s\n", securityQuestions[2]);
    printf("Enter choice (1-3): ");
    user.secQ = inputNumber();
    if (user.secQ < 1 || user.secQ > 3){
        printf("\nInvalid security question choice!\n");
        return 0;
    }
    printf("Enter your answer (ONE word only you know): ");
    inputWord(answer, sizeof(answer));
    if (strchr(answer, ',') != NULL){
        printf("\nAnswer cannot contain comma!\n");
        return 0;
    }
    toLowerStr(answer);
    encrypt(answer, user.secA); /* answer o encrypted */
    user.role = role;
    fp = fopen(FILE_NAME, "a");
    if (fp == NULL){
        printf("File opening failed!\n");
        return 0;
    }
    writeUser(fp, &user);
    fclose(fp);
    printf("\nRegistration Successful!\n");
    printf("Your account has been created.\n");
    return 1;
}
/* ---------- Security Verification + Password Reset ---------- */
int securityVerification(struct User *user){
    char answer[50];
    char hashedAnswer[50];
    char newPass[50];
    char confirm[50];
    int show;
    printf("\n===== SECURITY VERIFICATION =====\n");
    printf("Too many wrong attempts.\n");
    printf("Question: %s\n", securityQuestions[user->secQ - 1]);
    printf("Enter your answer: ");
    inputWord(answer, sizeof(answer));
    toLowerStr(answer);
    encrypt(answer, hashedAnswer);
    if (strcmp(hashedAnswer, user->secA) != 0){
        printf("\nWrong answer! Returning to main page...\n");
        return 0;
    }
    printf("\nVerified! Set a new password.\n");
    show = askShow();
    getPassword("Enter new password: ", newPass, show);
    if (!validPassword(newPass)){
        printf("\nInvalid Password! Need 6 digits and 1 special symbol.\n");
        printf("Returning to main page...\n");
        return 0;
    }
    getPassword("Confirm new password: ", confirm, show);
    if (strcmp(newPass, confirm) != 0){
        printf("\nPasswords do not match! Returning to main page...\n");
        return 0;
    }
    if (!updatePassword(user->email, newPass)) {
        printf("\nCould not update password!\n");
        return 0;
    }
    currentUser = *user;
    printf("\nPassword reset successful!\n");
    printf("Login Successful!\n");
    printf("Welcome, %s!\n", user->name);
    return 1;
}
/* ---------- Login for Car Owner & Guard ---------- */
int loginUser(int selectedRole){
    struct User user;
    char email[60];
    char password[50];
    char hashed[50];
    int attempt;
    int show;
    printf("\n========== LOGIN ==========\n");
    printf("Enter email: ");
    inputWord(email, sizeof(email));
    if (!findUser(email, selectedRole, &user)){
        printf("\nInvalid email or role!\n");
        return 0;
    }
    show = askShow();
    for (attempt = 1; attempt <= MAX_ATTEMPTS; attempt++) {
        getPassword("Enter password: ", password, show);
        encrypt(password, hashed); /* input ke encrypt kore file er sathe milano */
        if (strcmp(user.password, hashed) == 0) {
            currentUser = user;
            printf("\nLogin Successful!\n");
            printf("Welcome, %s!\n", user.name);
            return 1;
        }
        if (attempt < MAX_ATTEMPTS)
            printf("\nWrong password! %d attempt(s) left.\n", MAX_ATTEMPTS - attempt);
    }
    /* 3 wrong passwords -> security question */
    return securityVerification(&user);
}
/* ---------- Admin Login (fixed password + secret code) ---------- */
int adminLogin(void){
    char password[50];
    char code[50];
    int attempt;
    int show;
    printf("\n========== ADMIN LOGIN ==========\n");
    show = askShow();
    for (attempt = 1; attempt <= MAX_ATTEMPTS; attempt++){
        getPassword("Enter admin password: ", password, show);
        getPassword("Enter secret code: ", code, show);
        if (strcmp(password, ADMIN_PASSWORD) == 0 &&
            strcmp(code, ADMIN_CODE) == 0){
            strcpy(currentUser.name, "Admin");
            strcpy(currentUser.email, "admin");
            currentUser.role = ADMIN;
            printf("\nLogin Successful!\n");
            printf("Welcome, Admin!\n");
            return 1;
        }
        if (attempt < MAX_ATTEMPTS)
            printf("\nWrong password or code! %d attempt(s) left.\n", MAX_ATTEMPTS - attempt);
    }
    printf("\nToo many wrong attempts! Returning to main page...\n");
    return 0;
}
/* ---------- PARKING FILE AND LINKED LIST ---------- */
struct Vehicle *createVehicle(int slot, char token[], char type[],
                              char number[], char owner[], char email[],
                              char phone[], char parkTime[])
{
    struct Vehicle *newVehicle;
    newVehicle = (struct Vehicle *)malloc(sizeof(struct Vehicle));
    if (newVehicle == NULL){
        printf("Memory allocation failed.\n");
        exit(1);
    }
    newVehicle->slot = slot;
    strcpy(newVehicle->token, token);
    strcpy(newVehicle->type, type);
    strcpy(newVehicle->number, number);
    strcpy(newVehicle->owner, owner);
    strcpy(newVehicle->email, email);
    strcpy(newVehicle->phone, phone);
    strcpy(newVehicle->parkTime, parkTime);
    newVehicle->parkedAt = time(NULL);
    newVehicle->paid = 0;
    strcpy(newVehicle->payMethod, "None");
    newVehicle->next = NULL;
    return newVehicle;
}

void saveParkingData(void){
    FILE *fp;
    struct Vehicle *temp = head;
    fp = fopen(PARKING_FILE, "w");
    if (fp == NULL){
        printf("Warning: parking data could not be saved.\n");
        return;
    }
    fprintf(fp, "%d\n", nextToken);
    while (temp != NULL){
        fprintf(fp, "%d|%s|%s|%s|%s|%s|%s|%s|%lld|%d|%s\n",
                temp->slot, temp->token, temp->type, temp->number,
                temp->owner, temp->email, temp->phone, temp->parkTime,
                (long long)temp->parkedAt, temp->paid, temp->payMethod);
        temp = temp->next;
    }
    fclose(fp);
}
void loadParkingData(void){
    FILE *fp;
    char line[512];
    char *part;
    char *fields[11];
    int i, slot;
    struct Vehicle *newVehicle, *tail = NULL;
    fp = fopen(PARKING_FILE, "r");
    if (fp == NULL)
        return;
    if (fgets(line, sizeof(line), fp) != NULL){
        nextToken = atoi(line);
        if (nextToken < 1001)
            nextToken = 1001;
    }
    while (fgets(line, sizeof(line), fp) != NULL){
        line[strcspn(line, "\n")] = '\0';
        part = strtok(line, "|");
        for (i = 0; i < 11 && part != NULL; i++){
            fields[i] = part;
            part = strtok(NULL, "|");
        }
        if (i == 8 || i == 11){
            slot = atoi(fields[0]);
            newVehicle = createVehicle(slot, fields[1], fields[2],
                                       fields[3], fields[4], fields[5],
                                       fields[6], fields[7]);

            /* notun format hole billing data load hobe, puran 8-field record e default thakbe */
            if (i == 11){
                newVehicle->parkedAt = (time_t)atoll(fields[8]);
                newVehicle->paid = atoi(fields[9]);
                strncpy(newVehicle->payMethod, fields[10],
                        sizeof(newVehicle->payMethod) - 1);
                newVehicle->payMethod[sizeof(newVehicle->payMethod) - 1] = '\0';
            }
            if (head == NULL)
                head = newVehicle;
            else
                tail->next = newVehicle;

            tail = newVehicle;
        }
    }
    fclose(fp);
}
void getCurrentTime(char text[]){
    time_t now = time(NULL);
    struct tm *current = localtime(&now);
    strftime(text, 30, "%d-%m-%Y %I:%M %p", current);
}
int isSlotOccupied(int slot){
    struct Vehicle *temp = head;
    while (temp != NULL){
        if (temp->slot == slot)
            return 1;
        temp = temp->next;
    }
    return 0;
}
int findEmptySlot(void){
    int i;
    for (i = 1; i <= TOTAL_SLOTS; i++){
        if (!isSlotOccupied(i))
            return i;
    }
    return -1;
}
void showEmptySlots(void){
    int i, count = 0;
    printf("\nAvailable slots: ");
    for (i = 1; i <= TOTAL_SLOTS; i++){
        if (!isSlotOccupied(i)){
            printf("%d ", i);
            count++;
        }
    }
    if (count == 0)
        printf("No slots available.");

    printf("\n");
}
struct Vehicle *findByNumber(char number[]){
    struct Vehicle *temp = head;
    while (temp != NULL){
        if (sameText(temp->number, number))
            return temp;
        temp = temp->next;
    }
    return NULL;
}
struct Vehicle *findByToken(char token[]){
    struct Vehicle *temp = head;
    while (temp != NULL){
        if (sameText(temp->token, token))
            return temp;
        temp = temp->next;
    }
    return NULL;
}
int validPhone(char phone[]){
    int i, length = (int)strlen(phone);
    if (length < 7 || length > 15)
        return 0;
    for (i = 0; i < length; i++) {
        if (!isdigit((unsigned char)phone[i]))
            return 0;
    }
    return 1;
}
void parkVehicle(int byOwner){
    int slot, choice;
    char type[20], number[100], owner[50], email[60];
    char phone[20], token[20], parkTime[30];
    struct Vehicle *newVehicle, *found;
    slot = findEmptySlot();
    if (slot == -1) {
        printf("Parking area is full.\n");
        return;
    }
    showEmptySlots();
    printf("\nVehicle type:\n1. Bus\n2. Motorcycle\n3. Car\n");
    printf("Enter choice: ");
    choice = inputNumber();
    if (choice == 1)
        strcpy(type, "Bus");
    else if (choice == 2)
        strcpy(type, "Motorcycle");
    else if (choice == 3)
        strcpy(type, "Car");
    else{
        printf("Invalid vehicle type.\n");
        return;
    }
    printf("Enter vehicle number/name plate: ");
    inputLine(number, sizeof(number));
    if (number[0] == '\0'){
        printf("Vehicle number cannot be empty.\n");
        return;
    }
    removePipe(number);
    found = findByNumber(number);
    if (found != NULL){
        printf("This vehicle is already parked. Token: %s, Slot: %d\n",
               found->token, found->slot);
        return;
    }
    if (byOwner) {
        strcpy(owner, currentUser.name);
        strcpy(email, currentUser.email);
    }
    else{
        printf("Enter owner's name: ");
        inputLine(owner, sizeof(owner));
        if (owner[0] == '\0'){
            printf("Owner name cannot be empty.\n");
            return;
        }
        removePipe(owner);
        strcpy(email, "N/A");
    }
    while (1){
        printf("Enter owner's phone number (7-15 digits): ");
        inputWord(phone, sizeof(phone));
        if (validPhone(phone))
            break;
        printf("Invalid phone number.\n");
    }
    sprintf(token, "DIU-%d", nextToken);
    nextToken++;
    getCurrentTime(parkTime);
    newVehicle = createVehicle(slot, token, type, number, owner,
                               email, phone, parkTime);
    newVehicle->next = head;
    head = newVehicle;
    saveParkingData();
    printf("\nVehicle parked successfully!\n");
    printf("Token: %s\nSlot: %d\nType: %s\nVehicle: %s\n",
           token, slot, type, number);
    printf("Owner: %s\nPhone: %s\nTime: %s\n",
           owner, phone, parkTime);
}
void showPhoneHidden(char phone[]){
    int length = (int)strlen(phone);
    int i;
    if (length <= 4){
        printf("%s", phone);
        return;
    }
    for (i = 0; i < length - 4; i++)
        printf("*");
    printf("%s", phone + length - 4);
}
void vehicleExit(void){
    char token[20], number[100], lastFour[20], correct[20], confirm[10];
    int length;
    struct Vehicle *temp = head, *previous = NULL;
    printf("Enter token: ");
    inputWord(token, sizeof(token));
    while (temp != NULL && !sameText(temp->token, token)){
        previous = temp;
        temp = temp->next;
    }
    if (temp == NULL){
        printf("Token not found. Vehicle cannot be released.\n");
        return;
    }
    printf("Registered phone: ");
    showPhoneHidden(temp->phone);
    printf("\nEnter vehicle number: ");
    inputLine(number, sizeof(number));
    if (!sameText(number, temp->number)){
        printf("Vehicle number does not match.\n");
        return;
    }
    length = (int)strlen(temp->phone);
    if (length >= 4)
        strcpy(correct, temp->phone + length - 4);
    else
        strcpy(correct, temp->phone);
    printf("Enter last 4 digits of phone: ");
    inputWord(lastFour, sizeof(lastFour));

    if (strcmp(lastFour, correct) != 0){
        printf("Phone verification failed.\n");
        return;
    }
    printf("Has the attendant physically checked the vehicle? (Y/N): ");
    inputWord(confirm, sizeof(confirm));
    if (confirm[0] != 'Y' && confirm[0] != 'y'){
        printf("Vehicle exit cancelled.\n");
        return;
    }
    if (previous == NULL)
        head = temp->next;
    else
        previous->next = temp->next;
    printf("\nVehicle exit approved. Slot %d is now available.\n", temp->slot);
    free(temp);
    saveParkingData();
}
void searchVehicle(void){
    int choice, slot, found;
    char token[20], number[100], owner[50];
    struct Vehicle *temp;
    while (1){
        printf("\n========== SEARCH ==========\n");
        printf("1. Search by Token\n");
        printf("2. Search by Vehicle Number\n");
        printf("3. Search by Owner Name\n");
        printf("4. Search by Slot\n");
        printf("5. Back\n");
        printf("Enter choice: ");
        choice = inputNumber();
        if (choice == 1){
            printf("Enter token: ");
            inputWord(token, sizeof(token));
            temp = findByToken(token);
            if (temp == NULL)
                printf("Vehicle not found.\n");
            else
                printf("Token: %s | Slot: %d | Vehicle: %s | Owner: %s\n",
                       temp->token, temp->slot, temp->number, temp->owner);
        }
        else if (choice == 2){
            printf("Enter vehicle number: ");
            inputLine(number, sizeof(number));
            temp = findByNumber(number);
            if (temp == NULL)
                printf("Vehicle not found.\n");
            else
                printf("Token: %s | Slot: %d | Type: %s | Owner: %s\n",
                       temp->token, temp->slot, temp->type, temp->owner);
        }
        else if (choice == 3){
            printf("Enter owner name: ");
            inputLine(owner, sizeof(owner));
            temp = head;
            found = 0;
            while (temp != NULL){
                if (sameText(temp->owner, owner)){
                    printf("Token: %s | Slot: %d | Vehicle: %s\n",
                           temp->token, temp->slot, temp->number);
                    found = 1;
                }
                temp = temp->next;
            }
            if (!found)
                printf("No vehicle found for this owner.\n");
        }
        else if (choice == 4){
            printf("Enter slot number: ");
            slot = inputNumber();
            if (slot < 1 || slot > TOTAL_SLOTS){
                printf("Invalid slot. Choose 1 to %d.\n", TOTAL_SLOTS);
                continue;
            }
            temp = head;
            while (temp != NULL && temp->slot != slot)
                temp = temp->next;
            if (temp == NULL)
                printf("Slot %d is available.\n", slot);
            else
                printf("Slot %d occupied by %s. Token: %s\n",
                       slot, temp->number, temp->token);
        }
        else if (choice == 5){
            return;
        }
        else
        {
            printf("Invalid choice.\n");
        }
    }
}
void showSlots(int detailed){
    int i;
    struct Vehicle *temp;
    printf("\n========== PARKING SLOTS ==========\n");
    for (i = 1; i <= TOTAL_SLOTS; i++) {
        temp = head;
        while (temp != NULL && temp->slot != i)
            temp = temp->next;
        if (temp == NULL) {
            printf("Slot %d: AVAILABLE\n", i);
        }
        else{
            printf("Slot %d: OCCUPIED - %s\n", i, temp->type);
            if (detailed){
                printf("  Vehicle: %s | Token: %s\n",
                       temp->number, temp->token);
            }
        }
    }
}
void showVehicles(void){
    struct Vehicle *temp = head;
    if (temp == NULL) {
        printf("No vehicles are parked.\n");
        return;
    }
    printf("\n========== PARKED VEHICLES ==========\n");
    while (temp != NULL){
        printf("Token: %s | Slot: %d | Type: %s\n",
               temp->token, temp->slot, temp->type);
        printf("Vehicle: %s | Owner: %s\n",
               temp->number, temp->owner);
        temp = temp->next;
    }
}
void parkingSummary(void){
    int total = 0, cars = 0, motorcycles = 0, buses = 0;
    int available;
    struct Vehicle *temp = head;
    while (temp != NULL){
        total++;
        if (strcmp(temp->type, "Car") == 0)
            cars++;
        else if (strcmp(temp->type, "Motorcycle") == 0)
            motorcycles++;
        else if (strcmp(temp->type, "Bus") == 0)
            buses++;

        temp = temp->next;
    }
    available = TOTAL_SLOTS - total;
    printf("\n========== PARKING SUMMARY ==========\n");
    printf("Total slots: %d\nOccupied: %d\nAvailable: %d\n",
           TOTAL_SLOTS, total, available);
    printf("Cars: %d\nMotorcycles: %d\nBuses: %d\n",
           cars, motorcycles, buses);
}
void myParkingInfo(void){
    struct Vehicle *temp = head;
    int found = 0;
    printf("\n========== MY PARKING INFORMATION ==========\n");
    while (temp != NULL){
        if (strcmp(temp->email, currentUser.email) == 0){
            printf("Token: %s | Slot: %d | Type: %s\n",
                   temp->token, temp->slot, temp->type);
            printf("Vehicle: %s | Phone: %s | Time: %s\n",
                   temp->number, temp->phone, temp->parkTime);
            found = 1;
        }
        temp = temp->next;
    }
    if (!found)
        printf("You have no parked vehicle.\n");
}
/* ---------- BILLING (Car Owner) ---------- */
int hourlyRate(char type[]){
    if (strcmp(type, "Bus") == 0)
        return RATE_BUS;
    if (strcmp(type, "Car") == 0)
        return RATE_CAR;
    return RATE_BIKE; /* Motorcycle */
}
/* Ek ghonta er kom hole-o 1 ghonta dhora hobe, minimum 1 hour */
int parkedHours(struct Vehicle *v){
    double seconds = difftime(time(NULL), v->parkedAt);
    int hours;
    if (seconds < 0)
        seconds = 0;
    hours = (int)((seconds + 3599) / 3600);
    if (hours < 1)
        hours = 1;
    return hours;
}
int totalCharge(struct Vehicle *v){
    return parkedHours(v) * hourlyRate(v->type);
}
int dueAmount(struct Vehicle *v){
    int due = totalCharge(v) - v->paid;
    return due > 0 ? due : 0;
}
int ownsVehicle(struct Vehicle *v){
    return strcmp(v->email, currentUser.email) == 0;
}
void showRateChart(void){
    printf("Parking rate: Bus %d Tk/hr | Car %d Tk/hr | Bike %d Tk/hr\n",
           RATE_BUS, RATE_CAR, RATE_BIKE);
    printf("(Part of an hour is counted as 1 full hour)\n");
}
void printVehicleBill(struct Vehicle *v){
    printf("\nToken: %s | Slot: %d | Type: %s | Vehicle: %s\n",
           v->token, v->slot, v->type, v->number);
    printf("Parked at: %s\n", v->parkTime);
    printf("Hours: %d x %d Tk = Total %d Tk\n",
           parkedHours(v), hourlyRate(v->type), totalCharge(v));
    printf("Paid: %d Tk (%s) | Due: %d Tk\n",
           v->paid, v->payMethod, dueAmount(v));
}
/* 1. Show Bill */
void showBill(void){
    struct Vehicle *temp = head;
    int found = 0;
    printf("\n========== MY BILL ==========\n");
    showRateChart();
    while (temp != NULL){
        if (ownsVehicle(temp)){
            printVehicleBill(temp);
            found = 1;
        }
        temp = temp->next;
    }
    if (!found)
        printf("\nYou have no parked vehicle.\n");
}
/* 2. Pay Bill */
void payBill(void){
    struct Vehicle *temp = head, *selected = NULL;
    char token[20], timeNow[30];
    const char *methodName;
    int count = 0, due, method;
    while (temp != NULL){
        if (ownsVehicle(temp)){
            count++;
            selected = temp;
        }
        temp = temp->next;
    }
    if (count == 0){
        printf("\nYou have no parked vehicle.\n");
        return;
    }
    /* Ekadhik gari thakle token diye select korte hobe */
    if (count > 1){
        printf("\nEnter token of the vehicle to pay for: ");
        inputWord(token, sizeof(token));
        selected = findByToken(token);
        if (selected == NULL || !ownsVehicle(selected)){
            printf("Token not found in your vehicles.\n");
            return;
        }
    }
    printf("\n========== PAY BILL ==========\n");
    printVehicleBill(selected);
    due = dueAmount(selected);
    if (due == 0){
        printf("\nNo due amount. Your bill is already paid.\n");
        return;
    }
    printf("\nAmount to pay: %d Tk\n", due);
    printf("\nSelect payment method:\n");
    printf("1. Cash\n2. bKash\n3. Nagad\n4. Rocket\n5. Cancel\n");
    printf("Enter choice: ");
    method = inputNumber();
    if (method == 1)
        methodName = "Cash";
    else if (method == 2)
        methodName = "bKash";
    else if (method == 3)
        methodName = "Nagad";
    else if (method == 4)
        methodName = "Rocket";
    else if (method == 5)
    {
        printf("Payment cancelled.\n");
        return;
    }
    else
    {
        printf("Invalid payment method.\n");
        return;
    }
    selected->paid += due;
    strcpy(selected->payMethod, methodName);
    saveParkingData();
    getCurrentTime(timeNow);
    printf("\n----- PAYMENT RECEIPT -----\n");
    printf("Token: %s | Vehicle: %s\n", selected->token, selected->number);
    printf("Paid: %d Tk via %s\n", due, methodName);
    printf("Time: %s\n", timeNow);
    printf("Payment successful!\n");
}
/* 3. See My Token Number */
void seeMyToken(void){
    struct Vehicle *temp = head;
    int found = 0;
    printf("\n========== MY TOKEN NUMBER ==========\n");
    while (temp != NULL) {
        if (ownsVehicle(temp)){
            printf("Token: %s | Slot: %d | Type: %s | Vehicle: %s\n",
                   temp->token, temp->slot, temp->type, temp->number);
            found = 1;
        }
        temp = temp->next;
    }
    if (!found)
        printf("You have no parked vehicle, so no token.\n");
}
/* 4. Billing Summary */
void billingSummary(void){
    struct Vehicle *temp = head;
    int count = 0, sumCharge = 0, sumPaid = 0, sumDue = 0;
    printf("\n========== BILLING SUMMARY ==========\n");
    showRateChart();
    while (temp != NULL){
        if (ownsVehicle(temp))
        {
            count++;
            printf("\n%d) Token: %s | %s | %s\n",
                   count, temp->token, temp->type, temp->number);
            printf("   Hours: %d | Rate: %d Tk/hr | Total: %d Tk\n",
                   parkedHours(temp), hourlyRate(temp->type), totalCharge(temp));
            printf("   Paid: %d Tk (%s) | Due: %d Tk | Status: %s\n",
                   temp->paid, temp->payMethod, dueAmount(temp),
                   dueAmount(temp) == 0 ? "PAID" : "UNPAID");

            sumCharge += totalCharge(temp);
            sumPaid += temp->paid;
            sumDue += dueAmount(temp);
        }
        temp = temp->next;
    }
    if (count == 0){
        printf("\nYou have no parked vehicle.\n");
        return;
    }
    printf("\n-----------------------------------\n");
    printf("Vehicles: %d\nTotal charge: %d Tk\nTotal paid: %d Tk\nTotal due: %d Tk\n",
           count, sumCharge, sumPaid, sumDue);
}
void freeMemory(void){
    struct Vehicle *temp;
    while (head != NULL){
        temp = head;
        head = head->next;
        free(temp);
    }
}
/* ---------- DASHBOARDS AND MENUS ---------- */
void adminMenu(void)
{
    int choice;
    while (1) {
        printf("\n========== ADMIN DASHBOARD ==========\n");
        printf("1. Show Parking Slots\n2. Park Vehicle\n");
        printf("3. Vehicle Exit\n4. Search Vehicle\n");
        printf("5. Show Available Slots\n6. Show Parked Vehicles\n");
        printf("7. Parking Summary\n8. Logout\n");
        printf("Enter choice: ");
        choice = inputNumber();
        switch (choice){
        case 1:
            showSlots(1);
            break;
        case 2:
            parkVehicle(0);
            break;
        case 3:
            vehicleExit();
            break;
        case 4:
            searchVehicle();
            break;
        case 5:
            showEmptySlots();
            break;
        case 6:
            showVehicles();
            break;
        case 7:
            parkingSummary();
            break;
        case 8:
            printf("Admin logged out.\n");
            return;
        default:
            printf("Invalid choice.\n");
        }
    }
}
void ownerMenu(void){
    int choice;
    while (1){
        printf("\n========== CAR OWNER DASHBOARD ==========\n");
        printf("1. View Parking Slots\n2. Park My Vehicle\n");
        printf("3. View Available Slots\n4. View My Parking Information\n");
        printf("5. Show Bill\n6. Pay Bill\n");
        printf("7. See My Token Number\n8. Billing Summary\n");
        printf("9. Logout\n");
        printf("Enter choice: ");
        choice = inputNumber();
        switch (choice){
        case 1:
            showSlots(0);
            break;
        case 2:
            parkVehicle(1);
            break;
        case 3:
            showEmptySlots();
            break;
        case 4:
            myParkingInfo();
            break;
        case 5:
            showBill();
            break;
        case 6:
            payBill();
            break;
        case 7:
            seeMyToken();
            break;
        case 8:
            billingSummary();
            break;
        case 9:
            printf("Car owner logged out.\n");
            return;
        default:
            printf("Invalid choice.\n");
        }
    }
}
void guardMenu(void){
    int choice;
    while (1){
        printf("\n========== GUARD DASHBOARD ==========\n");
        printf("1. Show Parking Slots\n2. Park Vehicle\n");
        printf("3. Vehicle Exit\n4. Search Vehicle\n");
        printf("5. Show Available Slots\n6. Show Parked Vehicles\n");
        printf("7. Logout\n");
        printf("Enter choice: ");
        choice = inputNumber();
        switch (choice){
        case 1:
            showSlots(1);
            break;
        case 2:
            parkVehicle(0);
            break;
        case 3:
            vehicleExit();
            break;
        case 4:
            searchVehicle();
            break;
        case 5:
            showEmptySlots();
            break;
        case 6:
            showVehicles();
            break;
        case 7:
            printf("Guard logged out.\n");
            return;
        default:
            printf("Invalid choice.\n");
        }
    }
}
void showDashboard(int role){
    if (role == ADMIN)
        adminMenu();
    else if (role == CAR_OWNER)
        ownerMenu();
    else if (role == GUARD)
        guardMenu();
}
/* ---------- MAIN FUNCTION ---------- */
int main(void){
    int role, choice, loggedIn;
    createFileIfNeeded(); /* program shuru hole CSV file ready kore */
    loadParkingData();
    while (1){
        loggedIn = 0;
        printf("\n====================================\n");
        printf(" DAFFODIL INTERNATIONAL UNIVERSITY\n");
        printf("     PARKING MANAGEMENT SYSTEM\n");
        printf("====================================\n");
        printf("1. Admin\n2. Car Owner\n3. Guard\n4. Exit\n");
        printf("Select your role: ");
        role = inputNumber();
        if (role == 4){
            saveParkingData();
            freeMemory();
            printf("Thank you for using the system.\n");
            break;
        }
        if (role < 1 || role > 3){
            printf("Invalid role.\n");
            continue;
        }
        if (role == ADMIN){
            loggedIn = adminLogin();
        }
        else{
            printf("\n1. Already Registered? Login\n");
            printf("2. Not Registered? Registration\n");
            printf("Enter choice: ");
            choice = inputNumber();
            if (choice == 1){
                loggedIn = loginUser(role);
            }
            else if (choice == 2){
                if (registration(role)){
                    printf("\nPlease login to continue.\n");
                    loggedIn = loginUser(role);
                }
            }
            else{
                printf("Invalid choice.\n");
                continue;
            }
        }
        if (loggedIn)
            showDashboard(role);
    }
    return 0;
}