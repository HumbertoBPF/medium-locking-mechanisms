# include <pthread.h>
# include <stdio.h>
# include <unistd.h>
# include <stdatomic.h>
# include <stdbool.h>

# define STATUS_CODE_OK 200

/* Implementation of a ticket lock */
typedef struct __lock {
    _Atomic int ticket;
    _Atomic int turn;
} _lock;

void init(_lock *mutex) {
    mutex -> ticket = 0;
    mutex -> turn = 0;
}

/* 
This is just pseudo-code. Real Fetch-And-Set functions are provided by the hardware. C11 abstracts
this through the stdatomic library.

int FetchAndAdd(int *ptr) {
    int old = *ptr;         // Fetch the old value
    *ptr = old + 1;         // Increments the pointer
    return old;             // Returns the old value
}
*/


void lock(_lock *mutex) {
    int myturn = atomic_fetch_add(&mutex -> ticket, 1); // Issue a ticket for the thread asking for the lock
    while (atomic_load(&mutex -> turn) != myturn);      // The thread must wait for its turn
}

void unlock(_lock *mutex) {
    atomic_fetch_add(&mutex -> turn, 1);         // When a thread is done with the lock
                                                // Increment the turn to give opportunity for other threads to hold the lock
}

int number_successful_calls = 0;
_lock mutex;

typedef struct {
    char* thread_id;
    int n;
} CountParams;

int api_call() {
    /*
    For the sake of simplicity, this mock API call always returns 200. In a real-world scenario, the result would
    vary depending on several factors, such as the server availability and the application business rules.
    */
    usleep(200); // Heavy operation (e.g., I/O request)

    return STATUS_CODE_OK;
}

void* count(void* args) {
    CountParams* count_params = (CountParams *) args;
    for (int i = 0; i < count_params -> n; i++) {
        lock(&mutex);
        number_successful_calls += api_call() == STATUS_CODE_OK;
        unlock(&mutex);
        printf("Iteration number = %d in thread with thread_id = %s. Counter = %d\n", i, count_params -> thread_id, number_successful_calls);
    }
    return NULL;
}

int main() {
    pthread_t thread_1, thread_2;

    init(&mutex);

    CountParams params_1;
    params_1.thread_id = "thread 1";
    params_1.n = 1000;

    CountParams params_2;
    params_2.thread_id = "thread 2";
    params_2.n = 1000;

    // Trigger count function in both threads
    pthread_create(&thread_1, NULL, count, &params_1);
    pthread_create(&thread_2, NULL, count, &params_2);

    // Wait for both of them to complete
    pthread_join(thread_1, NULL);
    pthread_join(thread_2, NULL);

    printf("Final value: counter = %d\n", number_successful_calls);
    
    return 0;
}