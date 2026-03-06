#include <stdio.h>
#include <pthread.h>

// Configuration
#define NUM_ACCOUNTS 2
#define INITIAL_BALANCE 1000.0

// Account structure w/ mutex - given
typedef struct {
    int account_id;
    double balance;
    pthread_mutex_t lock; // Mutex for this account
} Account;

// Global shared array
Account accounts[NUM_ACCOUNTS];

// Mutex initialization - given
void initialize_accounts() {
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        accounts[i].account_id = i;
        accounts[i].balance = INITIAL_BALANCE;

        // Initialize the mutex
        pthread_mutex_init(&accounts[i].lock, NULL);
    }
}

// No deadlock transfer
void safe_transfer_ordered(int from, int to, double amount) {

    // Decide lock order
    int first;
    int second;

    if (from < to) {
        first = from;
        second = to;
    } else {
        first = to;
        second = from;
    }

    // Lock in order
    pthread_mutex_lock(&accounts[first].lock);
    printf("Thread %ld: Locked account %d\n", pthread_self(), first);

    pthread_mutex_lock(&accounts[second].lock);
    printf("Thread %ld: Locked account %d\n", pthread_self(), second);

    // Transfer
    accounts[from].balance -= amount;
    accounts[to].balance += amount;

    // Unlock in reverse
    pthread_mutex_unlock(&accounts[second].lock);
    pthread_mutex_unlock(&accounts[first].lock);
}

void* thread1(void *arg) {
    safe_transfer_ordered(0, 1, 100);
    return NULL;
}

void* thread2(void *arg) {
    safe_transfer_ordered(1, 0, 100);
    return NULL;
}

// Cleanup mutexes
void cleanup_mutexes() {
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        pthread_mutex_destroy(&accounts[i].lock);
    }
}
// Implement main function
int main() {
    printf("=== Phase 4: Deadlock Prevention Demo ===\n\n");

    // Initialize all accounts w/ function
    initialize_accounts();

    pthread_t t1, t2;

    pthread_create(&t1, NULL, thread1, NULL);
    pthread_create(&t2, NULL, thread2, NULL);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("\nFinal Balances:\n");
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        printf("   Account %d: #%.2f\n", i, accounts[i].balance);
    }

    cleanup_mutexes();
    return 0;
}
