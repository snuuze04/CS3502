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

// Updated Account structure w/ mutex - given
typedef struct {
    int account_id;
    double balance;
    int transaction_count;
    pthread_mutex_t lock; // Mutex for this account
} Account;

// Global shared array - causes race conditions
Account accounts[NUM_ACCOUNTS];

// Protecting shared total
double expected_total;
pthread_mutex_t expected_lock;

// Example of mutex initialization - given
void initialize_accounts() {
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        accounts[i].account_id = i;
        accounts[i].balance = INITIAL_BALANCE;
        accounts[i].transaction_count = 0;

        // Initialize the mutex
        pthread_mutex_init(&accounts[i].lock, NULL);
    }
}

// Example deposit function WITH proper protection - given
void deposit_safe(int account_id, double amount) {
    // Acquire lock BEFORE accessing shared data
    pthread_mutex_lock(&accounts[account_id].lock);

    // ===== CRITICAL SECTION =====
    // Only ONE thread cna execute this at a time for this account
    accounts[account_id].balance += amount;
    accounts[account_id].transaction_count++;
    // ============================

    // Release lock AFTER modifying shared data
    pthread_mutex_unlock(&accounts[account_id].lock);
}

/*                      1                          */
// safe withdrawal
void withdrawal_safe(int account_id, double amount) {
    // Lock BEFORE accessing shared data
    pthread_mutex_lock(&accounts[account_id].lock);

    // One thread at a time
    accounts[account_id].balance -= amount;
    accounts[account_id].transaction_count++;

    // Releasing lock after modification
    pthread_mutex_unlock(&accounts[account_id].lock);
}

/*                            2                        */
// Implementing the thread function
void* teller_thread(void* arg) {
    int teller_id = *((int*) arg); // Extract thread ID

    unsigned int seed = time(NULL) ^ pthread_self();

    for (int i = 0; i < TRANSACTIONS_PER_THREAD; i++) {
        // 2b: Randomly select an account (0 to NUM_ACCOUNTS - 1)
        int account_idx = rand_r(&seed) % NUM_ACCOUNTS;

        // 2c: Generate random amount from 1 to 100
        double amount = (rand_r(&seed) % 100) + 1;

        // 2d: Randomly choose deposit (1) or withdrawal (0)
        int operation = rand_r(&seed) % 2;

        // 2e: Call appropriate function
        if (operation == 1) {
            deposit_safe(account_idx, amount);

            pthread_mutex_lock(&expected_lock);
            expected_total += amount;
            pthread_mutex_unlock(&expected_lock);

            printf("Teller %d: Deposited $%.2f to Account %d\n", teller_id, amount, account_idx);
        } else {
            // calling SAFE withdrawal
            withdrawal_safe(account_idx, amount);

            pthread_mutex_lock(&expected_lock);
            expected_total -= amount;
            pthread_mutex_unlock(&expected_lock);

            printf("Teller %d: Withdrew $%.2f to Account %d\n", teller_id, amount, account_idx);
        }
    }

    return NULL;
}

// Mutex cleanup function
void cleanup_mutexes() {
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        pthread_mutex_destroy(&accounts[i].lock);
    }
    pthread_mutex_destroy(&expected_lock);
}

/*                        3                     */
// Implement main function
int main() {
    printf("=== Phase 2: Mutex Demo ===\n\n");

    // Performance timing START
    struct timespec start, end;
    clock_gettime (CLOCK_MONOTONIC, &start);

    // Initialize all accounts w/ function
    initialize_accounts();

    // initialize expected total
    expected_total = NUM_ACCOUNTS * INITIAL_BALANCE;
    pthread_mutex_init(&expected_lock, NULL);

    // Display initial state - given
    printf("Initial State:\n");
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        printf("  Account %d: $%.2f\n", i, accounts[i].balance);
    }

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
        printf("\nRACE CONDITION DETECTED!\n");
    } else {
        printf("\nSUCCESS! Race condition not detected.\n");
    }

    /*                 5                */
    // Print execution time
    printf("\nExecution time: %f seconds\n", execution_time);

    /*        4           */
    cleanup_mutexes();
    return 0;
}
