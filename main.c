#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <string.h>
#include <errno.h>

#define GPIO_PIN 69
#define GPIO_PIN_NAME "P8_09"
#define BUFFER_SIZE 10
#define TOTAL_BATCHES 5  // 5 batches * 10 data points = 50 total data points

// To store a timestamp and thread id
struct data_type {
    struct timespec timestamp;
    pthread_t thread_id;
};

struct data_type buffer[BUFFER_SIZE];
int batch_count = 0;
int current_batch = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond_data_ready = PTHREAD_COND_INITIALIZER;
pthread_cond_t cond_data_consumed = PTHREAD_COND_INITIALIZER;
int data_ready = 0;

void configure_gpio(){
    char command[50];
    // Set the pin mode
    snprintf(command, sizeof(command), "config-pin %s gpio", GPIO_PIN_NAME);
    system(command);

    FILE *fp;
    char gpio_path[50];
    snprintf(gpio_path, sizeof(gpio_path), "/sys/class/gpio/gpio%d", GPIO_PIN);
    // Export GPIO if not already exported
    if(access(gpio_path, F_OK) == -1){
        fp = fopen("/sys/class/gpio/export", "w");
        if(fp == NULL){
            perror("GPIO export");
            exit(EXIT_FAILURE);
        }
        fprintf(fp, "%d", GPIO_PIN);
        fclose(fp);
        usleep(100000); // 100ms delay
    }

    // Set direction to input
    char direction_path[60];
    snprintf(direction_path, sizeof(direction_path), "/sys/class/gpio/gpio%d/direction", GPIO_PIN);
    fp = fopen(direction_path, "w");
    if(fp == NULL){
        perror("GPIO direction");
        exit(EXIT_FAILURE);
    }
    fprintf(fp, "in");
    fclose(fp);

    // Set edge to rising for interrupts
    char edge_path[60];
    snprintf(edge_path, sizeof(edge_path), "/sys/class/gpio/gpio%d/edge", GPIO_PIN);
    fp = fopen(edge_path, "w");
    if(fp == NULL){
        perror("GPIO edge");
        exit(EXIT_FAILURE);
    }
    fprintf(fp, "rising");
    fclose(fp);
}

void* inputThread(void *arg) {
    configure_gpio();

    char gpio_value_path[60];
    snprintf(gpio_value_path, sizeof(gpio_value_path), "/sys/class/gpio/gpio%d/value", GPIO_PIN);
    int fd = open(gpio_value_path, O_RDONLY | O_NONBLOCK);
    if(fd < 0){
        perror("Error opening GPIO value file");
        pthread_exit(NULL);
    }

    int epfd = epoll_create1(0);
    if(epfd < 0){
        perror("epoll_create1 failed");
        close(fd);
        pthread_exit(NULL);
    }

    struct epoll_event ev;
    ev.events = EPOLLPRI | EPOLLET;
    ev.data.fd = fd;
    if(epoll_ctl(epfd, EPOLL_CTL_ADD, fd, &ev) < 0){
        perror("epoll_ctl failed");
        close(fd);
        close(epfd);
        pthread_exit(NULL);
    }

    char buf[64];

    while(current_batch < TOTAL_BATCHES) {
        struct epoll_event events;
        int nfds = epoll_wait(epfd, &events, 1, 5000);
        if(nfds < 0) {
            perror("epoll_wait error");
            break;
        }
        if(nfds == 0) {
            continue;  // Timeout
        }

        // Clear the event by reading the GPIO 
        lseek(fd, 0, SEEK_SET);
        if(read(fd, buf, sizeof(buf)) < 0) {
            perror("GPIO read error");
        }

        pthread_mutex_lock(&mutex);
        // Records timestamp and thread id when interrupt occuured.
        if(clock_gettime(CLOCK_MONOTONIC, &buffer[batch_count].timestamp) == -1){
            perror("clock_gettime error");
        }
        buffer[batch_count].thread_id = pthread_self();
        batch_count++;

        // When buffer is full signals outputed thread
        if(batch_count == BUFFER_SIZE){
            data_ready = 1;
            pthread_cond_signal(&cond_data_ready);
            // Waits till output thread has the batch
            pthread_cond_wait(&cond_data_consumed, &mutex);
            batch_count = 0;
            current_batch++;
        }
        pthread_mutex_unlock(&mutex);
    }

    close(fd);
    close(epfd);
    pthread_exit(NULL);
}

void* outputThread(void *arg) {
    FILE *fp = fopen("firstname_lastname_data.txt", "w");
    if(fp == NULL){
        perror("Error opening output file");
        pthread_exit(NULL);
    }

    while(current_batch < TOTAL_BATCHES || data_ready){
        pthread_mutex_lock(&mutex);
        while(!data_ready)
            pthread_cond_wait(&cond_data_ready, &mutex);

        // Write and print the BUFFER_SIZE data points.
        for(int i = 0; i < BUFFER_SIZE; i++){
            fprintf(fp, "%ld.%09ld %lu\n",
                    buffer[i].timestamp.tv_sec,
                    buffer[i].timestamp.tv_nsec,
                    (unsigned long) buffer[i].thread_id);
            printf("%ld.%09ld %lu\n",
                   buffer[i].timestamp.tv_sec,
                   buffer[i].timestamp.tv_nsec,
                   (unsigned long) buffer[i].thread_id);
        }
        fflush(fp);
        data_ready = 0;
        pthread_cond_signal(&cond_data_consumed);
        pthread_mutex_unlock(&mutex);
    }

    fclose(fp);
    pthread_exit(NULL);
}

int main(){
    pthread_t tid_input, tid_output;

    if(pthread_create(&tid_input, NULL, inputThread, NULL) != 0){
        perror("Failed to create input thread");
        exit(EXIT_FAILURE);
    }
    if(pthread_create(&tid_output, NULL, outputThread, NULL) != 0){
        perror("Failed to create output thread");
        exit(EXIT_FAILURE);
    }

    pthread_join(tid_input, NULL);
    pthread_join(tid_output, NULL);

    return 0;
}