#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>

#define MAX_NAME_LEN 50
#define MAX_LINE_LEN 200
#define BUBBLE_REPEATS 10
#define OTHER_REPEATS 1000
#define MAX_STUDENTS 1000 // 학생 수 1000명으로 제한하여 테스트 속도 개선

// ====================================================================
// 1. Student 구조체 및 타입 정의 
// ====================================================================
typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    char gender;
    int korean;
    int english;
    int math;
} Student;

// 정렬 함수 포인터 타입 정의 (비교 횟수, 데이터 크기, 비교 함수, 보조 메모리 사용량 포인터)
typedef long long (*SortFunc)(Student*, int, int(*)(const Student*, const Student*), size_t*);
typedef int (*CmpFunc)(const Student*, const Student*);

// 결과 저장 구조체
typedef struct {
    double avg_comparisons;
    double avg_memory_usage_bytes;
} SortResult;


// ====================================================================
// 2. CSV 로드 및 유틸리티 함수 (양식 준수 및 안정성 개선)
// ====================================================================

// ---------------- CSV 로드 (제시된 틀 유지 + MAX_STUDENTS 제한 적용) ----------------
Student* load_students(const char* filename, int* out_count) {
    FILE* fp = fopen(filename, "r");
    if (!fp) { perror("Failed to open file"); return NULL; }

    char line[MAX_LINE_LEN];
    int capacity = 10, count = 0;
    Student* arr = (Student*)malloc(sizeof(Student) * capacity);
    if (!arr) { perror("Memory allocation failed"); fclose(fp); return NULL; }

    // 첫 줄 헤더 스킵
    fgets(line, sizeof(line), fp);

    while (fgets(line, sizeof(line), fp)) {
        // MAX_STUDENTS 제한 로직
        if (count >= MAX_STUDENTS) {
            break;
        }

        if (count >= capacity) {
            capacity *= 2;
            Student* temp = (Student*)realloc(arr, sizeof(Student) * capacity);
            if (!temp) { perror("Reallocation failed"); free(arr); fclose(fp); return NULL; }
            arr = temp;
        }

        Student s = { 0 };
        char* token = strtok(line, ",");
        if (!token) continue; s.id = atoi(token);

        token = strtok(NULL, ",");
        if (!token) continue;
        // strncpy 사용 및 NULL 종료 보장
        while (isspace((unsigned char)*token)) token++;
        strncpy(s.name, token, MAX_NAME_LEN - 1);
        s.name[MAX_NAME_LEN - 1] = '\0';

        token = strtok(NULL, ",");
        if (!token) continue; s.gender = token[0];

        token = strtok(NULL, ",");
        if (!token) continue; s.korean = atoi(token);

        token = strtok(NULL, ",");
        if (!token) continue; s.english = atoi(token);

        token = strtok(NULL, ",");
        if (!token) continue;
        size_t len = strlen(token);
        if (len > 0 && token[len - 1] == '\n') token[len - 1] = '\0'; // 개행 문자 제거
        s.math = atoi(token);

        arr[count++] = s;
    }

    fclose(fp);

    Student* tight = realloc(arr, sizeof(Student) * count);
    if (!tight) {
        // 원본 틀의 경고 로직
        fprintf(stderr, "Warning: Tight reallocation failed, using original memory.\n");
        *out_count = count; return arr;
    }
    *out_count = count;
    return tight;
}

// ---------------- 기타 유틸리티 및 비교 함수 ----------------
void swap_students(Student* a, Student* b) {
    Student tmp = *a;
    *a = *b;
    *b = tmp;
}
Student* copy_students(Student* arr, int n) {
    Student* copy = (Student*) malloc(sizeof(Student) * n);
    if (!copy) { perror("Copy failed"); return NULL; }
    memcpy(copy, arr, sizeof(Student) * n);
    return copy;
}

// 동점 처리 기준: 국/영/수 순
int cmp_tiebreaker_asc(const Student* a, const Student* b) {
    if (a->korean != b->korean) return a->korean - b->korean;
    if (a->english != b->english) return a->english - b->english;
    return a->math - b->math;
}
int cmp_tiebreaker_desc(const Student* a, const Student* b) {
    if (a->korean != b->korean) return b->korean - a->korean;
    if (a->english != b->english) return b->english - a->english;
    return b->math - a->math;
}

// 8가지 정렬 기준 비교 함수
int cmp_id_asc(const Student* a, const Student* b) { return a->id - b->id; }
int cmp_id_desc(const Student* a, const Student* b) { return b->id - a->id; }
int cmp_name_asc(const Student* a, const Student* b) { return strcmp(a->name, b->name); }
int cmp_name_desc(const Student* a, const Student* b) { return strcmp(b->name, a->name); }
int cmp_gender_asc(const Student* a, const Student* b) { return a->gender - b->gender; }
int cmp_gender_desc(const Student* a, const Student* b) { return b->gender - a->gender; }

int cmp_grade_total_asc(const Student* a, const Student* b) {
    int sum_a = a->korean + a->english + a->math;
    int sum_b = b->korean + b->english + b->math;
    if (sum_a != sum_b) return sum_a - sum_b;
    return cmp_tiebreaker_asc(a, b);
}
int cmp_grade_total_desc(const Student* a, const Student* b) {
    int sum_a = a->korean + a->english + a->math;
    int sum_b = b->korean + b->english + b->math;
    if (sum_a != sum_b) return sum_b - sum_a;
    return cmp_tiebreaker_desc(a, b);
}


// ====================================================================
// 3. 9가지 정렬 알고리즘 구현 (비교/메모리 측정 포함)
// ====================================================================

// 1. Bubble Sort (O(1) Memory)
long long bubble_sort(Student* arr, int n, CmpFunc cmp, size_t* aux_memory_usage) {
    long long comparisons = 0; *aux_memory_usage = 0;
    for (int i = 0;i < n - 1;i++) {
        for (int j = 0;j < n - i - 1;j++) {
            comparisons++;
            if (cmp(&arr[j], &arr[j + 1]) > 0) { swap_students(&arr[j], &arr[j + 1]); }
        }
    }
    return comparisons;
}

// 2. Selection Sort (O(1) Memory)
long long selection_sort(Student* arr, int n, CmpFunc cmp, size_t* aux_memory_usage) {
    long long comparisons = 0; *aux_memory_usage = 0;
    for (int i = 0;i < n - 1;i++) {
        int min_idx = i;
        for (int j = i + 1;j < n;j++) {
            comparisons++;
            if (cmp(&arr[j], &arr[min_idx]) < 0) min_idx = j;
        }
        if (min_idx != i) { swap_students(&arr[i], &arr[min_idx]); }
    }
    return comparisons;
}

// 3. Insertion Sort (O(1) Memory)
long long insertion_sort(Student* arr, int n, CmpFunc cmp, size_t* aux_memory_usage) {
    long long comparisons = 0; *aux_memory_usage = 0;
    for (int i = 1;i < n;i++) {
        Student key = arr[i];
        int j = i - 1;
        while (j >= 0) {
            comparisons++;
            if (cmp(&arr[j], &key) > 0) {
                arr[j + 1] = arr[j]; j--;
            }
            else {
                break;
            }
        }
        arr[j + 1] = key;
    }
    return comparisons;
}

// 4. Shell Sort (O(1) Memory)
long long shell_sort(Student* arr, int n, CmpFunc cmp, size_t* aux_memory_usage) {
    long long comparisons = 0; *aux_memory_usage = 0;
    for (int gap = n / 2;gap > 0;gap /= 2) {
        for (int i = gap;i < n;i++) {
            Student temp = arr[i]; int j = i;
            while (j >= gap) {
                comparisons++;
                if (cmp(&arr[j - gap], &temp) > 0) {
                    arr[j] = arr[j - gap]; j -= gap;
                }
                else {
                    break;
                }
            }
            arr[j] = temp;
        }
    }
    return comparisons;
}

// 5. Quick Sort (O(log N) Stack Memory)
void quick_sort_rec(Student* arr, int low, int high, CmpFunc cmp, long long* comp) {
    if (low >= high) return;
    Student pivot = arr[high]; int i = low - 1;
    for (int j = low;j < high;j++) {
        (*comp)++;
        if (cmp(&arr[j], &pivot) <= 0) { i++; swap_students(&arr[i], &arr[j]); }
    }
    swap_students(&arr[i + 1], &arr[high]);
    int pi = i + 1;
    quick_sort_rec(arr, low, pi - 1, cmp, comp);
    quick_sort_rec(arr, pi + 1, high, cmp, comp);
}
long long quick_sort(Student* arr, int n, CmpFunc cmp, size_t* aux_memory_usage) {
    long long comp = 0;
    *aux_memory_usage = 0;
    quick_sort_rec(arr, 0, n - 1, cmp, &comp);
    return comp;
}

// 6. Heap Sort (O(1) Memory)
void heapify_rec(Student* arr, int n, int i, CmpFunc cmp, long long* comp) {
    int largest = i;
    int l = 2 * i + 1; int r = 2 * i + 2;
    if (l < n && (++(*comp), cmp(&arr[l], &arr[largest]) > 0)) largest = l;
    if (r < n && (++(*comp), cmp(&arr[r], &arr[largest]) > 0)) largest = r;
    if (largest != i) { swap_students(&arr[i], &arr[largest]); heapify_rec(arr, n, largest, cmp, comp); }
}
long long heap_sort(Student* arr, int n, CmpFunc cmp, size_t* aux_memory_usage) {
    long long comp = 0; *aux_memory_usage = 0;
    for (int i = n / 2 - 1;i >= 0;i--) heapify_rec(arr, n, i, cmp, &comp);
    for (int i = n - 1;i > 0;i--) { swap_students(&arr[0], &arr[i]); heapify_rec(arr, i, 0, cmp, &comp); }
    return comp;
}

// 7. Merge Sort (O(N) Memory)
long long merge_and_count(Student* arr, int l, int m, int r, CmpFunc cmp) {
    int n1 = m - l + 1, n2 = r - m;
    // 임시 배열 할당 크기
    Student* temp = (Student*)malloc(sizeof(Student) * (r - l + 1));
    if (!temp) return 0;

    long long comp = 0; int i = 0, j = 0, k = l;

    // 임시 배열에 복사
    memcpy(temp, arr + l, sizeof(Student) * n1);
    memcpy(temp + n1, arr + m + 1, sizeof(Student) * n2);

    while (i < n1 && j < n2) {
        comp++;
        if (cmp(&temp[i], &temp[n1 + j]) <= 0) arr[k++] = temp[i++];
        else arr[k++] = temp[n1 + j++];
    }
    while (i < n1) arr[k++] = temp[i++];
    while (j < n2) arr[k++] = temp[n1 + j++];

    free(temp);
    return comp;
}
long long merge_sort_rec(Student* arr, int l, int r, CmpFunc cmp) {
    long long comp = 0;
    if (l < r) {
        int m = l + (r - l) / 2;
        comp += merge_sort_rec(arr, l, m, cmp);
        comp += merge_sort_rec(arr, m + 1, r, cmp);
        comp += merge_and_count(arr, l, m, r, cmp);
    }
    return comp;
}
long long merge_sort(Student* arr, int n, CmpFunc cmp, size_t* aux_memory_usage) {
    // 최대 O(N) 메모리 사용을 측정합니다.
    *aux_memory_usage = n * sizeof(Student);
    return merge_sort_rec(arr, 0, n - 1, cmp);
}

// 8. Radix Sort (Non-Comparison, O(N) Memory) - ID 기준
long long radix_sort(Student* arr, int n, CmpFunc cmp, size_t* aux_memory_usage) {
    int max_id = 0;
    for (int i = 0;i < n;i++) { if (arr[i].id > max_id) max_id = arr[i].id; }

    // O(N) 크기의 임시 배열 + 10개의 카운팅 배열 메모리 사용
    *aux_memory_usage = n * sizeof(Student) + 10 * sizeof(int);

    Student* temp_arr = (Student*)malloc(n * sizeof(Student));
    if (!temp_arr) return 0;

    for (int exp = 1; max_id / exp > 0; exp *= 10) {
        int count[10] = { 0 };

        for (int i = 0;i < n;i++) count[(arr[i].id / exp) % 10]++;
        for (int i = 1;i < 10;i++) count[i] += count[i - 1];
        for (int i = n - 1;i >= 0;i--) {
            temp_arr[count[(arr[i].id / exp) % 10] - 1] = arr[i];
            count[(arr[i].id / exp) % 10]--;
        }
        memcpy(arr, temp_arr, sizeof(Student) * n);
    }
    free(temp_arr);
    return 0; // 비교 횟수 없음
}

// 9. Tree Sort (BST, O(N) Memory)
typedef struct Node { Student data; struct Node* left, * right; } Node;
Node* new_node(Student key) {
    Node* n = (Node*) malloc(sizeof(Node));
    if (!n) { perror("Tree Node allocation failed"); exit(EXIT_FAILURE); }
    n->data = key; n->left = n->right = NULL; return n;
}
Node* insert(Node* root, Student key, long long* comp, CmpFunc cmp) {
    if (!root) return new_node(key);
    (*comp)++;
    if (cmp(&key, &root->data) < 0) root->left = insert(root->left, key, comp, cmp);
    else root->right = insert(root->right, key, comp, cmp);
    return root;
}
void inorder(Node* root, Student* arr, int* idx) {
    if (!root) return;
    inorder(root->left, arr, idx);
    arr[(*idx)++] = root->data;
    inorder(root->right, arr, idx);
}
void free_tree(Node* root) {
    if (!root) return;
    free_tree(root->left);
    free_tree(root->right);
    free(root);
}
long long tree_sort(Student* arr, int n, CmpFunc cmp, size_t* aux_memory_usage) {
    long long comp = 0;
    // O(N) 크기의 노드 메모리 사용을 측정합니다.
    *aux_memory_usage = n * sizeof(Node);
    Node* root = NULL;
    for (int i = 0;i < n;i++) root = insert(root, arr[i], &comp, cmp);
    int idx = 0; inorder(root, arr, &idx);
    free_tree(root);
    return comp;
}


// ====================================================================
// 4. 수행 및 평균 측정 함수
// ====================================================================

SortResult run_average_full(Student* arr, int n, SortFunc sort_func, int repeats, CmpFunc cmp) {
    long long total_comp = 0;
    size_t total_mem = 0;
    size_t last_mem = 0;

    for (int i = 0; i < repeats; i++) {
        // 원본 배열 복사
        Student* temp = copy_students(arr, n);
        if (!temp) { SortResult err = { -1.0, -1.0 }; return err; }

        last_mem = 0;
        // 정렬 함수 실행 및 비교/메모리 측정
        total_comp += sort_func(temp, n, cmp, &last_mem);
        total_mem += last_mem;

        free(temp);
    }

    SortResult result;
    result.avg_comparisons = (double)total_comp / repeats;
    result.avg_memory_usage_bytes = (double)total_mem / repeats;
    return result;
}


// ====================================================================
// 5. 메인 함수 (8가지 기준 모두 출력)
// ====================================================================
int main() {
    int n;
   
    Student* students = load_students("C:\\Users\\stn04\\Downloads\\dataset_id_ascending.csv", &n);
    if (!students) return 1;

    // 실행 속도 개선을 위해 버퍼 비우기 설정
    setvbuf(stdout, NULL, _IONBF, 0);

    printf("--- 과제 A: 9가지 정렬 성능 측정 (%d 학생, MAX_STUDENTS=%d 적용) ---\n", n, MAX_STUDENTS);

    struct {
        char* name;
        SortFunc func;
        int repeats;
        int is_stable;
        int is_comparison;
    } algos[] = {
        {"1. Bubble", bubble_sort, BUBBLE_REPEATS, 1, 1},
        {"2. Selection", selection_sort, OTHER_REPEATS, 0, 1},
        {"3. Insertion", insertion_sort, OTHER_REPEATS, 1, 1},
        {"4. Shell", shell_sort, OTHER_REPEATS, 0, 1},
        {"5. Quick", quick_sort, OTHER_REPEATS, 0, 1},
        {"6. Heap", heap_sort, OTHER_REPEATS, 0, 1},
        {"7. Merge", merge_sort, OTHER_REPEATS, 1, 1},
        {"8. Radix", radix_sort, OTHER_REPEATS, 1, 0},
        {"9. Tree (BST)", tree_sort, OTHER_REPEATS, 0, 1}
    };

    struct {
        char* name;
        CmpFunc func;
        int key_is_unique; // ID만 1
        int is_gender_sort; // GENDER 정렬만 1
    } cmp_targets[] = {
        {"ID 오름차순", cmp_id_asc, 1, 0},
        {"ID 내림차순", cmp_id_desc, 1, 0},
        {"NAME 오름차순", cmp_name_asc, 0, 0},
        {"NAME 내림차순", cmp_name_desc, 0, 0},
        {"GENDER 오름차순", cmp_gender_asc, 0, 1},
        {"GENDER 내림차순", cmp_gender_desc, 0, 1},
        {"GRADE 합 오름차순", cmp_grade_total_asc, 0, 0},
        {"GRADE 합 내림차순", cmp_grade_total_desc, 0, 0}
    };

    // 8가지 정렬 기준 전체 순회
    for (int c = 0; c < 8; c++) {
        printf("\n>> 정렬 기준: %s\n", cmp_targets[c].name);
        printf("-------------------------------------------------------------------\n");

        // 9가지 정렬 알고리즘 전체 순회
        for (int a = 0; a < 9; a++) {

            // --- 정렬 기준별 SKIP 조건 처리 ---

            // 1. 중복 데이터 조건 (ID 기준이 아닐 경우 힙/트리 정렬 생략)
            if (!cmp_targets[c].key_is_unique &&
                (strcmp(algos[a].name, "6. Heap") == 0 || strcmp(algos[a].name, "9. Tree (BST)") == 0)) {
                printf("%-15s (x%d): **SKIP** (Non-Unique Key)\n", algos[a].name, algos[a].repeats);
                continue;
            }

            // 2. GENDER 기준 (Stable 정렬만 사용)
            if (cmp_targets[c].is_gender_sort && !algos[a].is_stable) {
                printf("%-15s (x%d): **SKIP** (Not Stable)\n", algos[a].name, algos[a].repeats);
                continue;
            }

            // 3. Radix Sort는 ID(정수형 키) 기준으로만 실행
            if (strcmp(algos[a].name, "8. Radix") == 0 && !cmp_targets[c].key_is_unique) {
                printf("%-15s (x%d): **SKIP** (Requires ID Key)\n", algos[a].name, algos[a].repeats);
                continue;
            }


            SortResult res = run_average_full(students, n, algos[a].func, algos[a].repeats, cmp_targets[c].func);

            printf("%-15s (x%d): Avg Comp: ", algos[a].name, algos[a].repeats);
            if (algos[a].is_comparison) {
                printf("**%.2f**", res.avg_comparisons);
            }
            else {
                printf("**0.00**"); // Non-comparison sort (Radix)
            }
            printf(", Avg Mem: %.0f Bytes\n", res.avg_memory_usage_bytes);
        }
    }

    free(students);
    return 0;
}