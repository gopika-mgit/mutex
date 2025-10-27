#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

char shared_text[128] = {0}; // shared data
int  ready = 0;
int  done  = 0;

void* writer_thread(void* _) {
    const char* msgs[] = {
        "Hello from writer",
        "Mutex keeps us safe",
        "Last message"
    };
    const int N = sizeof(msgs) / sizeof(msgs[0]);

    for (int i = 0; i < N; i++) {
        pthread_mutex_lock(&lock);
        strcpy(shared_text, msgs[i]); // write shared data
        ready = 1;                    // mark as ready
        pthread_mutex_unlock(&lock);
        usleep(150 * 1000);           // simulate work (150 ms)
    }

    pthread_mutex_lock(&lock);
    done = 1;
    pthread_mutex_unlock(&lock);
    return NULL;
}

void* reader_thread(void* _) {
    for (;;) {
        pthread_mutex_lock(&lock);
        if (ready) {
            printf("Reader: %s\n", shared_text);
            ready = 0;                // consumed
        }
        int finished = done;          // snapshot
        pthread_mutex_unlock(&lock);

        if (finished && !ready) break; // nothing left and writer is done
        usleep(50 * 1000);            // small pause to avoid busy CPU
    }
    return NULL;
}

int main(void) {
    pthread_t t_writer, t_reader;

    pthread_create(&t_writer, NULL, writer_thread, NULL);
    pthread_create(&t_reader, NULL, reader_thread, NULL);

    pthread_join(t_writer, NULL);
    pthread_join(t_reader, NULL);

    pthread_mutex_destroy(&lock);
    return 0;
}
