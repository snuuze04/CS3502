#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

// Configuration
#define NUM_ACCOUNTS 2
#define NUM_THREADS 2
#define TRANSACTIONS_PER_THREAD 10
#define INITIAL_BALANCE 1000.0

// Account data structure
typedef struct {
    int account_id;
    double balance;
    int transaction_count;
} Account;

// Global shared array - causes race conditions
Account accounts[NUM_ACCOUNTS];

// Example deposit WITH race condition
void deposit_unsafe(int account_id, double amount) {
    // READ
    double current_balance = accounts[account_id].balance;

    // MODIFY (simulate processing time)
    usleep(1); // increases likelihood of race condition
    double new_balance = current_balance + amount;

    // WRITE (another thread might have changed balance between READ and WRITE)
    accounts[account_id].balance = new_balance;
    accounts[account_id].transaction_count++;
}

/*                      1                          */
// unsafe withdrawal
void withdrawal_unsafe(int account_id, double amount) {
    // READ
    double current_balance = accounts[account_id].balance;

    // MODIFY (subtract instead of add)
    usleep(1);
    double new_balance = current_balance - amount;

    // WRITE
    accounts[account_id].balance = new_balance;
    accounts[account_id].transaction_count++;
}

/*                            2                        */
// Implementing the thread function
void* teller_thread(void* arg) {
    int teller_id = *((int*) arg); // Extract thread ID

    // 2a: Initialize thread-safe random seed
    unsigned int seed = time(NULL) ^ pthread_self(); // NOTE: this works in linux VM

    for (int i = 0; i < TRANSACTIONS_PER_THREAD; i++) {
        // 2b: Randomly select an account (0 to NUM_ACCOUNTS - 1)
        int account_idx = rand_r(&seed) % NUM_ACCOUNTS;

        // 2c: Generate random amount from 1 to 100
        double amount = (rand_r(&seed) % 100) + 1;

        // 2d: Randomly choose deposit (1) or withdrawal (0)
        int operation = rand_r(&seed) % 2;

        // 2e: Call appropriate function
        if (operation == 1) {
            deposit_unsafe(account_idx, amount);
            printf("Teller %d: Deposited $%.2f to Account %d\n", teller_id, amount, account_idx);
        } else {
            // calling unsafe withdrawal
            withdrawal_unsafe(account_idx, amount);
        }
    }

    return NULL;
}

/*                        3                     */
// Implement main function
int main() {
    printf("=== Phase 1: Race Conditions Demo ===\n\n");

    // Performance timing START
    struct timespec start, end;
    clock_gettime (CLOCK_MONOTONIC, &start);

    // 3a: Initialize all accounts
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        accounts[i].account_id = i;
        accounts[i].balance = INITIAL_BALANCE;
        accounts[i].transaction_count = 0;
    }

    // Display initial state - given
    printf("Initial State:\n");
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        printf("  Account %d: $%.2f\n", i, accounts[i].balance);
    }

    // 3b: Calculate expected final balance
    double expected_total = NUM_ACCOUNTS * INITIAL_BALANCE;

    printf("\nExpected total: $%.2f\n\n", expected_total);

    // 3c: Create thread and thread ID arrays
    pthread_t threads[NUM_THREADS];
    int thread_ids[NUM_THREADS]; // Separate array for IDs - given

    // 3d: Create all threads
    for (int i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i; // Store ID persistently - given

        pthread_create(&threads[i], NULL, teller_thread, &thread_ids[i]);
    }

    // 3e: Wait for all threads to complete
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    // Stopping timer
    clock_gettime (CLOCK_MONOTONIC, &end);

    double execution_time = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1000000000.0;

    // 3f: Calculate and display results
    printf("\n=== Final Results ===\n");
    double actual_total = 0.0;

    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        printf("Account %d: $%.2f (%d transactions)\n", i, accounts[i].balance, accounts[i].transaction_count);
        actual_total += accounts[i].balance;
    }

    printf("\nExpected total: $%.2f\n", expected_total);
    printf("\nActual total: $%.2f\n", actual_total);
    printf("\nDifference: $%.2f\n", actual_total - expected_total);

    // 3g: Add race condition detection message
    if (expected_total != actual_total) {
        printf("\nRACE CONDITION DETECTED\n");
        printf("Run the program multiple times");
    }

    // Print execution time
    printf("\nExecution time: %f seconds\n", execution_time);

    return 0;
}
