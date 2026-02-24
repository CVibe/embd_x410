#include <pthread.h>
#include <unistd.h> // sysconf()

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

#define WATERMARK UINT64_C(0xBAADF00DDEADBEEF)
#define STACK_SIZE 262144 //256KB

int secsPassed5(time_t t1, time_t t2) {
    return labs(difftime(t1, t2)) >= 5;
}

void *stack_monitor_entry(void *p) {
  uint64_t* stack_ptr = (uint64_t*)p;
  size_t stack_size64 = STACK_SIZE/(sizeof(uint64_t));
  size_t stackfree1, stackfree2;
  bool notified1 = false;
  bool notified2 = false;
  
  time_t prev_time = time(NULL);
  time_t curr_time;

  while(1){
    curr_time = time(NULL);
    stackfree1 = 0;
    stackfree2 = 0;
    for(int i = 0; i < stack_size64; ++i){
      if(((uint64_t*)(stack_ptr[0]))[i] == WATERMARK){
        stackfree1+=sizeof(uint64_t);
      }
      if(((uint64_t*)(stack_ptr[1]))[i] == WATERMARK){
        stackfree2+=sizeof(uint64_t);
      }
    }

    if((stackfree1 < 4000) && !notified1){
      printf("WARNING Thread1: less than 4000 Bytes unused\n");
      notified1 = true;
    }
    if((stackfree2 < 4000) && !notified2){
      printf("WARNING Thread2: less than 4000 Bytes unused\n");
      notified2 = true;
    }
    
    if(secsPassed5(prev_time, curr_time)){
      printf("Thread1 stack usage: %ld/%d Bytes\n", STACK_SIZE-stackfree1, STACK_SIZE);
      printf("Thread2 stack usage: %ld/%d Bytes\n", STACK_SIZE-stackfree2, STACK_SIZE);
      prev_time = time(NULL);
    }
  }

}

void burn_cycles(){
  for(int i=0; i < 1024*1024; ++i);
}

void *thread_entry1(void *p) {
  // puts("Hello from thread");

  uint8_t memory[128 * 1024];
  while(1){
    burn_cycles();
    sleep(1);
  }


  return NULL;
}

void *thread_entry2(void *p) {
  // puts("Hello from thread");

  uint8_t memory[250 * 1024];
  sleep(10);
  memset(memory, 'A', 250*1024);
  while(1){
    burn_cycles();
    sleep(1);
  }


  return NULL;
}

void *allocate_stack(const size_t stack_size_in_bytes) {
  const size_t align_to = sysconf(_SC_PAGESIZE);
  void *aligned_stack_ptr = aligned_alloc(align_to, stack_size_in_bytes);
  return aligned_stack_ptr;
}

void posix_thread_experiment() {
  void *thread_stack_mem_ptr[2] = {NULL};
  pthread_t posix_thread[3] = {0};
  pthread_attr_t pthread_attributes[2] = {0};
  const size_t stack_size = STACK_SIZE;

  int status = pthread_attr_init(&(pthread_attributes[0]));
  if (0 == status) {
    // puts("Success: pthread_attr_init()");
    thread_stack_mem_ptr[0] = allocate_stack(stack_size);
    status = pthread_attr_setstack(&(pthread_attributes[0]), thread_stack_mem_ptr[0], stack_size);
  }

  status = pthread_attr_init(&(pthread_attributes[1]));
  if (0 == status) {
    // puts("Success: pthread_attr_init()");
    thread_stack_mem_ptr[1] = allocate_stack(stack_size);
    status = pthread_attr_setstack(&(pthread_attributes[1]), thread_stack_mem_ptr[1], stack_size);
  }

  ////////////////////////////////////
  // TODO:
  ////////////////////////////////////
  // Write a pattern on all of the memory that will be used for thread stack
  // In other words, you are writing a "watermark pattern"
  size_t stack_size64 = stack_size/sizeof(uint64_t);
  for(int i = 0; i < stack_size64; ++i){
    ((uint64_t*)(thread_stack_mem_ptr[0]))[i] = WATERMARK;
    ((uint64_t*)(thread_stack_mem_ptr[1]))[i] = WATERMARK;
  }

  if (0 == status) {
    // puts("Success: pthread_attr_setstack()");
    status = pthread_create(&(posix_thread[0]), &(pthread_attributes[0]), thread_entry1, NULL);
    status = pthread_create(&(posix_thread[1]), &(pthread_attributes[1]), thread_entry2, NULL);
    status = pthread_create(&(posix_thread[2]), NULL, stack_monitor_entry, thread_stack_mem_ptr);
  }

  if (0 != status) {
    puts("ERROR: Failed to create thread");
  }

  // Wait for the thread to exit:
  for (int i = 0; i < 3; i++) {
      pthread_join(posix_thread[i], NULL);
  }

  // |----|   <- lower memory which is thread_stack_mem_ptr
  // |----|
  // |----|

  ////////////////////////////////////
  // TODO:
  ////////////////////////////////////
  // Count all the bytes with the watermark intact
  
  // for(int i = 0; i < stack_size64; ++i){
  //   printf("((uint64_t*)thread_stack_mem_ptr)[%d] = 0x%lX\n", i, ((uint64_t*)thread_stack_mem_ptr)[i]);
  //   ((uint64_t*)thread_stack_mem_ptr)[i] = WATERMARK;
  // }

  // uint32_t unused_stack_space = 0;
  // for(int i = 0; i < stack_size64; ++i){
  //   if(((uint64_t*)thread_stack_mem_ptr)[i] == WATERMARK){
  //     unused_stack_space++;
  //   }
  // }
  // printf("Total bytes un-used: %u / %u\n", (unsigned)(unused_stack_space * sizeof(uint64_t)), (unsigned)stack_size);
}

int main(int argc, char **argv) {
  ////////////////////////////////////
  // TODO
  // How much memory is the main() thread launched with? 8MB
  // uint8_t memory[(8 * 1024 * 1024)-8000] = { 0 };
  ////////////////////////////////////

  posix_thread_experiment();
  return 0;
}