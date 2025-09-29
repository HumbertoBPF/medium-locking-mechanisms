# include <pthread.h>
# include <stdio.h>
# include <unistd.h>

# define STATUS_CODE_OK 200

int number_successful_calls = 0;
pthread_mutex_t lock;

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
        pthread_mutex_lock(&lock);
        number_successful_calls += api_call() == STATUS_CODE_OK;
        pthread_mutex_unlock(&lock);
        printf("Iteration number = %d in thread with thread_id = %s. Counter = %d\n", i, count_params -> thread_id, number_successful_calls);
    }
    return NULL;
}

int main() {
    pthread_t thread_1, thread_2;

    CountParams params_1;
    params_1.thread_id = "thread 1";
    params_1.n = 100;

    CountParams params_2;
    params_2.thread_id = "thread 2";
    params_2.n = 100;

    // Trigger count function in both threads
    pthread_create(&thread_1, NULL, count, &params_1);
    pthread_create(&thread_2, NULL, count, &params_2);

    // Wait for both of them to complete
    pthread_join(thread_1, NULL);
    pthread_join(thread_2, NULL);

    printf("Final value: counter = %d\n", number_successful_calls);
    
    return 0;
}