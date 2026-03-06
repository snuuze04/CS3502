#include <stdio.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>

// Configuration
#define NUM_ACCOUNTS 2
#define INITIAL_BALANCE 1000.0

// Updated Account structure w/ mutex - given
typedef struct {
    int account_id;
    double balance;
    pthread_mutex_t lock; // Mutex for this account
} Account;

// Global shared array - causes race conditions
Account accounts[NUM_ACCOUNTS];

// Example of mutex initialization - given
void initialize_accounts() {
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        accounts[i].account_id = i;
        accounts[i].balance = INITIAL_BALANCE;

        // Initialize the mutex
        pthread_mutex_init(&accounts[i].lock, NULL);
    }
}

// Conceptual example showing HOW deadlock occurs - given
void transfer_deadlock_example(int from_id, int to_id, double amount) {
    // Lock source account
    pthread_mutex_lock(&accounts[from_id].lock);
    printf("Thread %ld: Locked account %d\n", pthread_self(), from_id);

    // Balance check
    if (accounts[from_id].account_id < amount) {
        printf("Thread %ld: Insufficient funds in account %d\n", pthread_self(), from_id);
    }

    // Simulate processing delay
    usleep(100);

    // Try to lock destination account
    printf("Thread %ld: Waiting for account %d\n", pthread_self(), to_id);
    pthread_mutex_unlock(&accounts[to_id].lock);

    // Transfer (never reached if deadlocked)
    accounts[from_id].balance -= amount;
    accounts[to_id].balance += amount;

    pthread_mutex_unlock(&accounts[to_id].lock);
    pthread_mutex_unlock(&accounts[from_id].lock);
}

// Deadlocking threads
void* thread1(void *arg) {
    transfer_deadlock_example(0, 1, 100);
    return NULL;
}

void* thread2(void *arg) {
    transfer_deadlock_example(1, 0, 100);
    return NULL;
}

// Implement main function
int main() {
    printf("=== Phase 3: Deadlock Demo ===\n\n");

    // Initialize all accounts w/ function
    initialize_accounts();
    
    pthread_t t1, t2;
    pthread_create(&t1, NULL, thread1, NULL);
    pthread_create(&t2, NULL, thread2, NULL);
    
    // Deadlock detection
    time_t start = time(NULL);
    while (1) {
        if (time(NULL) - start > 5) {
            printf("\nDeadlock detected!\n");
            break;
        }
    }
    
    return 0;
}
