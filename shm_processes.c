#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define ITERATIONS 25
#define MAX_SLEEP 5
#define MAX_DEPOSIT 100
#define MAX_WITHDRAW 50

void dear_old_dad(volatile int *bank_account, volatile int *turn) {
    srand((unsigned int)time(NULL) ^ (unsigned int)getpid());

    for (int i = 0; i < ITERATIONS; i++) {
        int sleep_sec = rand() % (MAX_SLEEP + 1);
        sleep((unsigned int)sleep_sec);

        int account = *bank_account;

        while (*turn != 0) {
            /* no-op busy wait for parent's turn */
        }

        if (account <= 100) {
            int balance = rand() % (MAX_DEPOSIT + 1);
            if (balance % 2 == 0) {
                account += balance;
                printf("Dear old Dad: Deposits $%d / Balance = $%d\n", balance, account);
            } else {
                printf("Dear old Dad: Doesn't have any money to give\n");
            }
        } else {
            printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", account);
        }

        fflush(stdout);
        *bank_account = account;
        *turn = 1;
    }
}

void poor_student(volatile int *bank_account, volatile int *turn) {
    srand((unsigned int)time(NULL) ^ (unsigned int)getpid() ^ 0x5A5A5A5Au);

    for (int i = 0; i < ITERATIONS; i++) {
        int sleep_sec = rand() % (MAX_SLEEP + 1);
        sleep((unsigned int)sleep_sec);

        int account = *bank_account;

        while (*turn != 1) {
            /* no-op busy wait for child's turn */
        }

        int balance = rand() % (MAX_WITHDRAW + 1);
        printf("Poor Student needs $%d\n", balance);

        if (balance <= account) {
            account -= balance;
            printf("Poor Student: Withdraws $%d / Balance = $%d\n", balance, account);
        } else {
            printf("Poor Student: Not Enough Cash ($%d)\n", account);
        }

        fflush(stdout);
        *bank_account = account;
        *turn = 0;
    }
}

int main(void) {
    int shm_id = shmget(IPC_PRIVATE, 2 * sizeof(int), IPC_CREAT | 0666);
    if (shm_id < 0) {
        perror("shmget failed");
        exit(EXIT_FAILURE);
    }

    int *shm_ptr = (int *)shmat(shm_id, NULL, 0);
    if (shm_ptr == (int *)-1) {
        perror("shmat failed");
        shmctl(shm_id, IPC_RMID, NULL);
        exit(EXIT_FAILURE);
    }

    volatile int *bank_account = (volatile int *)&shm_ptr[0];
    volatile int *turn = (volatile int *)&shm_ptr[1];

    *bank_account = 0;
    *turn = 0;

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork failed");
        shmdt(shm_ptr);
        shmctl(shm_id, IPC_RMID, NULL);
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        poor_student(bank_account, turn);
        shmdt(shm_ptr);
        _exit(EXIT_SUCCESS);
    } else {
        dear_old_dad(bank_account, turn);
        wait(NULL);

        shmdt(shm_ptr);
        shmctl(shm_id, IPC_RMID, NULL);
    }

    return 0;
}
