// guttman.c
// #include <ctype.h>
#include <getopt.h>
// #include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE_LENGTH 1024

// 構造体
typedef struct {
  char *id;
  int *responses;
} Subject;

typedef struct {
  char **questions;
  int question_count;
  Subject *subjects;
  int subject_count;
} DataMatrix;

// プロトタイプ宣言
DataMatrix read_csv(const char *filename);
void free_matrix(DataMatrix *matrix);
void print_matrix(const DataMatrix *matrix, bool sorted);
int count_violations(const DataMatrix *matrix, bool sorted);
void sort_items(DataMatrix *matrix, int *sort_order);
void print_usage(const char *prog_name);

int main(int argc, char *argv[]) {
  bool sort = false;
  bool both = false;
  int opt;

  static struct option long_options[] = {{"sort", no_argument, 0, 's'},
                                         {"both", no_argument, 0, 'b'},
                                         {"help", no_argument, 0, 'h'},
                                         {0, 0, 0, 0}};

  while ((opt = getopt_long(argc, argv, "sbh", long_options, NULL)) != -1) {
    switch (opt) {
    case 's':
      sort = true;
      break;
    case 'b':
      both = true;
      break;
    case 'h':
      print_usage(argv[0]);
      return 0;
    default:
      print_usage(argv[0]);
      return 1;
    }
  }

  if (optind >= argc) {
    fprintf(stderr, "Error: No input file specified.\n");
    print_usage(argv[0]);
    return 1;
  }

  const char *filename = argv[optind];
  DataMatrix matrix = read_csv(filename);

  if (both || !sort) {
    printf("\n== Original item order (Guttman hypothesis) ==\n\n");
    print_matrix(&matrix, false);
    count_violations(&matrix, false);
  }

  if (both || sort) {
    printf("\n== Sorted by item easiness (SP-style) ==\n\n");
    print_matrix(&matrix, true);
    count_violations(&matrix, true);
  }

  free_matrix(&matrix);
  return 0;
}

void print_usage(const char *prog_name) {
  printf("Usage: %s [--sort|--both|--help] <csvfile>\n", prog_name);
}

DataMatrix read_csv(const char *filename) {
  FILE *file = fopen(filename, "r");
  if (!file) {
    perror("fopen");
    exit(EXIT_FAILURE);
  }

  char line[MAX_LINE_LENGTH];
  DataMatrix matrix = {0};

  // ヘッダ
  fgets(line, sizeof(line), file);
  char *token = strtok(line, ",\n");
  token = strtok(NULL, ",\n");

  while (token) {
    matrix.questions =
        realloc(matrix.questions, (matrix.question_count + 1) * sizeof(char *));
    matrix.questions[matrix.question_count] = strdup(token);
    matrix.question_count++;
    token = strtok(NULL, ",\n");
  }

  while (fgets(line, sizeof(line), file)) {
    token = strtok(line, ",\n");
    Subject subj = {0};
    subj.id = strdup(token);
    subj.responses = calloc(matrix.question_count, sizeof(int));

    for (int i = 0; i < matrix.question_count; i++) {
      token = strtok(NULL, ",\n");
      subj.responses[i] = token ? atoi(token) : 0;
    }

    matrix.subjects =
        realloc(matrix.subjects, (matrix.subject_count + 1) * sizeof(Subject));
    matrix.subjects[matrix.subject_count++] = subj;
  }

  fclose(file);
  return matrix;
}

void free_matrix(DataMatrix *matrix) {
  for (int i = 0; i < matrix->question_count; i++) {
    free(matrix->questions[i]);
  }
  free(matrix->questions);

  for (int i = 0; i < matrix->subject_count; i++) {
    free(matrix->subjects[i].id);
    free(matrix->subjects[i].responses);
  }
  free(matrix->subjects);
}

void print_matrix(const DataMatrix *matrix, bool sorted) {
  int *sort_order = malloc(matrix->question_count * sizeof(int));
  for (int i = 0; i < matrix->question_count; i++)
    sort_order[i] = i;
  if (sorted)
    sort_items((DataMatrix *)matrix, sort_order);

  printf("      ");
  for (int i = 0; i < matrix->question_count; i++)
    printf("%4s", matrix->questions[sort_order[i]]);
  printf("\n");

  for (int i = 0; i < matrix->subject_count; i++) {
    printf("%-6s", matrix->subjects[i].id);
    for (int j = 0; j < matrix->question_count; j++) {
      int idx = sort_order[j];
      printf("%4d", matrix->subjects[i].responses[idx]);
    }
    printf("\n");
  }
  free(sort_order);
}

int count_violations(const DataMatrix *matrix, bool sorted) {
  int *sort_order = malloc(matrix->question_count * sizeof(int));
  for (int i = 0; i < matrix->question_count; i++)
    sort_order[i] = i;
  if (sorted)
    sort_items((DataMatrix *)matrix, sort_order);

  int violations = 0;
  int max_errors = 0;

  for (int i = 0; i < matrix->subject_count; i++) {
    for (int j = 0; j < matrix->subject_count; j++) {
      if (i == j)
        continue;
      int count_i = 0, count_j = 0;
      for (int k = 0; k < matrix->question_count; k++) {
        count_i += matrix->subjects[i].responses[sort_order[k]];
        count_j += matrix->subjects[j].responses[sort_order[k]];
      }
      if (count_i > count_j) {
        for (int k = 0; k < matrix->question_count; k++) {
          int pi = matrix->subjects[i].responses[sort_order[k]];
          int pj = matrix->subjects[j].responses[sort_order[k]];
          if (pi < pj)
            violations++;
          max_errors++;
        }
      }
    }
  }

  printf("\n== Guttman violation count: %d ==\n", violations);
  printf("== Maximum possible errors: %d ==\n", max_errors);
  printf("== Reproducibility coefficient: %.4f ==\n",
         1.0 - (double)violations / max_errors);

  free(sort_order);
  return violations;
}

void sort_items(DataMatrix *matrix, int *sort_order) {
  double *averages = malloc(matrix->question_count * sizeof(double));
  for (int j = 0; j < matrix->question_count; j++) {
    int sum = 0;
    for (int i = 0; i < matrix->subject_count; i++) {
      sum += matrix->subjects[i].responses[j];
    }
    averages[j] = (double)sum / matrix->subject_count;
  }

  for (int i = 0; i < matrix->question_count - 1; i++) {
    for (int j = i + 1; j < matrix->question_count; j++) {
      if (averages[sort_order[i]] > averages[sort_order[j]]) {
        int temp = sort_order[i];
        sort_order[i] = sort_order[j];
        sort_order[j] = temp;
      }
    }
  }
  free(averages);
}
