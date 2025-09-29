# include <pthread.h>
# include <stdio.h>
# include <unistd.h>
# include <stdatomic.h>
# include <stdbool.h>

# define STATUS_CODE_OK 200

/* Implementation of a compare-and-swap lock */
typedef struct __lock {
    _Atomic bool held;
} _lock;

void init(_lock *mutex) {
    atomic_store(&mutex->held, false);
}

/* 
This is just pseudo-code. Real CAS functions are provided by the hardware. C11 abstracts
this through the stdatomic library.

bool CompareAndSwap(bool *ptr, bool expected, bool new) {
    bool original = *ptr;         // Fetch the old value
    
    if (original == expected) {  // Set the new value only if the expected value is in *ptr
        *ptr = new;
    }
          
    return original;             // Return the old value
}
*/

void lock(_lock *mutex) {
    bool expected = false;

    // Retry the exchange operation until it succeeds
    // atomic_compare_exchange_strong could be used as well, but atomic_compare_exchange_weak is
    // preferrable inside while loops for performance reasons (it may yield a false value despite 
    // the exchange operation suceeded, but this is OK since we have a retry logic)
    while (!atomic_compare_exchange_weak(&mutex -> held, &expected, true)) {
        expected = false;
    }
}

void unlock(_lock *mutex) {
    atomic_store(&mutex->held, false);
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