#include "ds/hashmap.h"
#include "ds/linked_list.h"
#include "ds/mstring.h"
#include "ds/tree.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#define sleep_ms(ms) Sleep(ms)
#else
#include <unistd.h>
#define sleep_ms(ms) usleep((ms) * 1000)
#endif

#define CLS "\033[2J\033[H"
#define ENDL "\n"
#define FILE_NAME "data.txt"

typedef struct Student {
  char id[20];
  char name[30];
  int score;
} Student;

Hashmap *map;
Tree tree;
Linked_list llist;

int cmpStudent(Student *des, Student *src) { return cmpstr(des->id, src->id); }

// Returns 1 if there's already same student.
int isStudentAlready(Student *std) {
  Student *got_std = map->get(map, std->id);
  if (got_std) {
    return cmpstr(got_std->id, std->id);
  } else {
    return 0;
  }
}

// Returns 0 if normal. 1 if there's already same student.
int insert_student(char *id, char *name, int score) {
  Student *std = (Student *)malloc(sizeof(Student));
  strcpy(std->id, id);
  strcpy(std->name, name);
  std->score = score;
  if (!isStudentAlready(std)) {
    llist.insert(&llist, llist.last, std);
    map->put(map, std->id, std);
    tree.insert(&tree, std->score, std);
    return 0;
  } else {
    free(std);
    return 1;
  }
}

void sync_w_ll() {
  LLNode *node = llist.begin;
  while (node != NULL) {
    Student *std = (Student *)node->data;
    if (std) {
      map->put(map, std->id, std);
      tree.insert(&tree, std->score, std);
    } else {
      LLNode *next = node->next;
      llist.remove(&llist, node);
      node = next;
    }
    node = node->next;
  }
}

uint load_from_file() {
  uint count = 0;

  FILE *fp = fopen(FILE_NAME, "r");
  if (!fp) {
    return 0;
  }

  char id[20];
  char name[30];
  int score;
  while (fscanf(fp, "%19s %29s %d", id, name, &score) == 3) {
    Student *new_std = (Student *)malloc(sizeof(Student));
    strcpy(new_std->id, id);
    strcpy(new_std->name, name);
    new_std->score = score;
    llist.insert(&llist, llist.last, new_std);
    count++;
  }

  return count;
}

void save_to_file() {
  FILE *fp = fopen(FILE_NAME, "w");
  if (!fp)
    return;

  LLNode *node = llist.begin;
  while (node != NULL) {
    Student *s = (Student *)node->data;
    fprintf(fp, "%s %s %d\n", s->id, s->name, s->score);
    node = node->next;
  }
  fclose(fp);
}

void refresh_stdin() {
  int c = 0;
  while ((c = getchar()) != '\n' && c != EOF) {
  }
}

// exclude null character from size parameter
char *get_input(size_t size) {
  char *temp = (char *)malloc((size + 1) * sizeof(char));
  fgets(temp, size + 1, stdin);
  int len = strlen(temp);
  if (len > 0 && temp[len - 1] == '\n') {
    temp[len - 1] = 0;
  } else {
    refresh_stdin();
  }
  return temp;
}

// Returns 1-6 action types. -1 when error
int get_action() {
  printf("학생 정보 데이터베이스" ENDL ENDL
         "1: 학생 정보 추가, 2: 학생 정보 조회, 3: 학생 정보 수정" ENDL
         "4: 점수 범위 "
         "기반 검색, 5: 성적순 조회, 6: 학생 정보 삭제, 7: 저장하고 "
         "나가기" ENDL "명령어를 입력하세요. > ");
  char *temp = get_input(2);
  if (temp[1] != 0) {
    return -1;
  }
  if (temp[0] <= '7' && temp[0] >= '1') {
    return temp[0] - '0';
  } else {
    return -1;
  }
}

void add_std() {
  printf("학번을 입력하세요 > ");
  char *id = get_input(20);

  printf("이름을 입력하세요 > ");
  char *name = get_input(30);

  printf("점수를 입력하세요 > ");
  char *score_input = get_input(3);
  string score_str = init_string(score_input, -1);
  int score = score_str.stoi(score_str);

  int overlap = insert_student(id, name, score);
  if (overlap) {
    printf("이미 존재하는 학생입니다." ENDL
           "학생 정보 수정을 이용해주세요." ENDL);
  } else {
    Student *std = (Student *)map->get(map, id);
    printf("성공적으로 추가하였습니다! (%s %s: %d점)" ENDL, std->id, std->name,
           std->score);
  }
}

Student *find_std_by_id() {
  printf("학번을 입력하세요 > ");
  char *id = get_input(20);
  Student *std = map->get(map, id);
  return std;
}

int remove_std() {
  Student *std = find_std_by_id();
  if (std == NULL) {
    return -1;
  }
  LLNode *llnode = llist.begin;
  while (llnode != NULL) {
    if (cmpStudent(llnode->data, std)) {
      llist.remove(&llist, llnode);
      break;
    }
    llnode = llnode->next;
  }
  map->remove(map, std->id);
  TreeNode *treenode = tree.find(&tree, std->score);
  Linked_list *treeList = treenode->data;
  if (treeList->begin == treeList->last) {
    tree.remove(&tree, treenode);
  } else {
    LLNode *treellnode = treeList->begin;
    while (treellnode != NULL) {
      if (cmpStudent(treellnode->data, std)) {
        treeList->remove(treeList, treellnode);
        break;
      }
      treellnode = treellnode->next;
    }
  }
  string str = init_string(std->id, -1);
  int deleted_id = str.stoi(str);
  free(std);
  return deleted_id;
}

int main() {
  map = init_hashmap(hashstr, cmpstr);
  tree = initTree(0);
  llist = init_linked_list();

  printf(CLS "데이터 로딩중..." ENDL);
  uint data_count = load_from_file();
  string load_success_str = init_string("발견된 데이터 없음.", -1);
  if (data_count > 0) {
    load_success_str.copy(&load_success_str,
                          "데이터 로딩 완료! %d개의 데이터 발견!");
    load_success_str.format(&load_success_str, 1, data_count);
  }
  printf("%s", load_success_str.c_str);
  printf(ENDL "자료구조체 데이터 동기화 중..." ENDL);
  sync_w_ll();
  printf("구조체간 동기화 완료!" ENDL);

  sleep_ms(2000);

  printf(CLS ENDL);
  while (1) {
    int action = get_action();
    if (action == 7)
      break;

    // 1: 학생 정보 추가
    // 2: 학생 정보 조회 (학번기반)
    // 3: 학생 정보 수정
    // 4: 점수 범위 기반 검색
    // 5: 성적순으로 출력
    // 6: 학생 정보 삭제
    // 7: 나가기 (위에 구현됨)
    switch (action) {
    case -1: {
      printf("올바르지 않은 입력입니다." ENDL);
      break;
    }
    case 1: {
      add_std();
      break;
    }
    case 2: {
      Student *found_std = find_std_by_id();
      if (found_std != NULL) {
        printf("학생 조회 성공!" ENDL "학번: %s, 이름: %s, 점수: %d" ENDL,
               found_std->id, found_std->name, found_std->score);
      } else {
        printf("존재하지 않는 학생입니다." ENDL);
      }
      break;
    }
    case 6: {
      int removed_success = remove_std();
      if (removed_success != -1) {
        printf("성공적으로 삭제되었습니다. (삭제된 학번: %d)" ENDL,
               removed_success);
      } else {
        printf("학생 정보 삭제가 실패하였습니다." ENDL);
      }
    }
    }

    printf(ENDL "엔터를 입력하여 계속.");
    char *wait = get_input(1);
    free(wait);
    printf(CLS);
  }

  save_to_file();
  free(map);

  return 0;
}
