#include <stdio.h>
#include <stdbool.h> 

struct Number {
  int number;
  int count;
  bool top;
  bool low;
};

struct Number list[900];
struct Number top_list[3];
struct Number low_list[3];

int num_numbers = 0;

int main(void) {
  FILE *fp = fopen("input", "r");
  if (fp == NULL) {
    printf("Unable to open file.");
    return 1;
  }

  int numbers;
  int count = 0;

  while(fscanf(fp, "%d", &numbers) == 1) {
    int found = 0;
    count++;
    for(int i = 0;i < num_numbers; i++) {
      if (list[i].number == numbers) {
        list[i].count++;
        found = 1;
        break;
      }
    }

    if (found == 0) {
      if (num_numbers == 900) {
        return 1;
      }

      list[num_numbers].number = numbers;
      list[num_numbers].count += 1;
      list[num_numbers].top = false;
      list[num_numbers].low = false;
      
      num_numbers++;
    }
  }

  fclose(fp);
  printf("Read %d numbers.\n", count);
  printf("Read %d unique numbers.\n", num_numbers);
  
  for (int i = 0;i < 3; i++) {
    int top_count = 0;
    int top_index = 0;
    for (int j = 0;j < num_numbers; j++) {
      if (list[j].count > top_count && list[j].top == false) {
        top_count = list[j].count;
        top_index = j;
      }
    }

    list[top_index].top = true;
    
    top_list[i] = list[top_index];
  }

  printf("\nChallenge 1: Highest Counts\n");

  for (int k = 0;k < 3; k++) {
    printf("number: %d\ncount: %d\n", top_list[k].number, top_list[k].count);
  }
  int top_result = top_list[0].number * top_list[1].number * top_list[2].number;
  printf("The result is: %d\n", top_result);



  for (int l = 0;l < 3;l++) {
    int low_count = 1000;
    int low_index = 0;

    for (int m = 0;m < num_numbers;m++) {
      if (list[m].count < low_count && list[m].low == false) {
        low_count = list[m].count;
        low_index = m;
      }
    }
    list[low_index].low = true;
    low_list[l] = list[low_index];
  }


  printf("\nChallenge 2: Lowest Counts\n");
  for (int n = 0;n < 3; n++) {
    printf("number: %d\ncount: %d\n", low_list[n].number, low_list[n].count);
  }
  int low_result = low_list[0].number * low_list[1].number * low_list[2].number;
  printf("The result is: %d\n", low_result);


  return 0;
}
