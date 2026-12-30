/* Examination Answer Script Evaluation Tracker */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_MARKS  100
#define PASS_MARKS 40

typedef enum { PENDING, EVALUATED } Status;

typedef struct {
    char usn[15];
    char subject[12];
    Status status;
    int marks;              /* valid only when status is EVALUATED */
} Script;

typedef struct {
    Script *data;           /* dynamic array of records */
    int size;               /* records in use */
    int capacity;           /* records allocated */
} ScriptList;

/* Read one line without the newline; extra characters are discarded */
static void readLine(const char *prompt, char *buf, int len)
{
    int c;
    printf("%s", prompt);
    if (!fgets(buf, len, stdin))
        exit(0);            /* end of input */
    if (strchr(buf, '\n'))
        buf[strcspn(buf, "\n")] = '\0';
    else
        while ((c = getchar()) != '\n' && c != EOF)
            ;
}

/* Read an integer in the range lo..hi, asking again if invalid */
static int readInt(const char *prompt, int lo, int hi)
{
    char buf[32], extra;
    int value;
    for (;;) {
        readLine(prompt, buf, sizeof buf);
        if (sscanf(buf, "%d %c", &value, &extra) == 1 && value >= lo && value <= hi)
            return value;
        printf("Invalid input. Enter a number from %d to %d.\n", lo, hi);
    }
}

/* Read a non-empty code (USN or subject code) in upper case */
static void readCode(const char *prompt, char *dest, int len)
{
    int i;
    do {
        readLine(prompt, dest, len);
    } while (dest[0] == '\0');
    for (i = 0; dest[i]; i++)
        dest[i] = (char)toupper((unsigned char)dest[i]);
}

/* Index of the record with this USN and subject, or -1 */
static int findRecord(const ScriptList *list, const char *usn, const char *sub)
{
    int i;
    for (i = 0; i < list->size; i++)
        if (strcmp(list->data[i].usn, usn) == 0 &&
            strcmp(list->data[i].subject, sub) == 0)
            return i;
    return -1;
}

static void printHeader(void)
{
    printf("%-12s %-9s %-10s %s\n", "USN", "Subject", "Status", "Marks");
}

static void printScript(const Script *s)
{
    printf("%-12s %-9s ", s->usn, s->subject);
    if (s->status == EVALUATED)
        printf("%-10s %d\n", "Evaluated", s->marks);
    else
        printf("%-10s -\n", "Pending");
}

/* Ask for the evaluation status and, if evaluated, the marks */
static void readEvaluation(Script *s)
{
    s->status = (Status)readInt("Status (0=Pending, 1=Evaluated): ", 0, 1);
    s->marks = 0;
    if (s->status == EVALUATED)
        s->marks = readInt("Marks (0-100): ", 0, MAX_MARKS);
}

/* Add a record, doubling the array when it is full */
static void addRecord(ScriptList *list)
{
    Script s;
    readCode("USN: ", s.usn, sizeof s.usn);
    readCode("Subject code: ", s.subject, sizeof s.subject);
    if (findRecord(list, s.usn, s.subject) != -1) {
        printf("Record already exists.\n");
        return;
    }
    readEvaluation(&s);
    if (list->size == list->capacity) {
        int newCap = list->capacity ? list->capacity * 2 : 2;
        Script *temp = realloc(list->data, newCap * sizeof *temp);
        if (!temp) {
            printf("Memory allocation failed.\n");
            return;
        }
        list->data = temp;
        list->capacity = newCap;
    }
    list->data[list->size++] = s;
    printf("Record added.\n");
}

static void updateRecord(ScriptList *list)
{
    char usn[15], sub[12];
    int i;
    readCode("USN: ", usn, sizeof usn);
    readCode("Subject code: ", sub, sizeof sub);
    i = findRecord(list, usn, sub);
    if (i == -1) {
        printf("Record not found.\n");
        return;
    }
    readEvaluation(&list->data[i]);
    printf("Record updated.\n");
}

/* Show every answer script belonging to one USN */
static void searchByUSN(const ScriptList *list)
{
    char usn[15];
    int i, found = 0;
    readCode("USN: ", usn, sizeof usn);
    for (i = 0; i < list->size; i++)
        if (strcmp(list->data[i].usn, usn) == 0) {
            if (!found++)
                printHeader();
            printScript(&list->data[i]);
        }
    if (!found)
        printf("No records found for %s.\n", usn);
}

static void listPending(const ScriptList *list)
{
    int i, count = 0;
    for (i = 0; i < list->size; i++)
        if (list->data[i].status == PENDING) {
            if (!count++)
                printHeader();
            printScript(&list->data[i]);
        }
    printf("Total pending: %d\n", count);
}

static void subjectSummary(const ScriptList *list)
{
    char sub[12];
    int i, total = 0, done = 0, passed = 0, sum = 0, high = 0, low = MAX_MARKS;
    readCode("Subject code: ", sub, sizeof sub);
    for (i = 0; i < list->size; i++) {
        const Script *s = &list->data[i];
        if (strcmp(s->subject, sub) != 0)
            continue;
        total++;
        if (s->status != EVALUATED)
            continue;
        done++;
        sum += s->marks;
        if (s->marks >= PASS_MARKS) passed++;
        if (s->marks > high) high = s->marks;
        if (s->marks < low) low = s->marks;
    }
    if (total == 0) {
        printf("No records for subject %s.\n", sub);
        return;
    }
    printf("Scripts: %d  Evaluated: %d  Pending: %d\n", total, done, total - done);
    if (done)
        printf("Average: %.2f  Highest: %d  Lowest: %d\nPassed: %d  Failed: %d\n",
               (double)sum / done, high, low, passed, done - passed);
}

int main(void)
{
    ScriptList list = { NULL, 0, 0 };
    int choice;
    do {
        printf("\n1.Add 2.Update 3.Search 4.Pending 5.Summary 6.Exit\n");
        choice = readInt("Enter choice: ", 1, 6);
        switch (choice) {
        case 1: addRecord(&list); break;
        case 2: updateRecord(&list); break;
        case 3: searchByUSN(&list); break;
        case 4: listPending(&list); break;
        case 5: subjectSummary(&list); break;
        }
    } while (choice != 6);
    free(list.data);
    return 0;
}
