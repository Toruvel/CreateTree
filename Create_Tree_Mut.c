
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

#define REF_LEN 50        // длина исходной последовательности
#define DEPTH 3           // глубина дерева
#define BRANCHING 2       // потомков на узел
#define ALPHABET "ACGT"   // алфавит
#define ALPH_SIZE 4
#define N_MUT 1           // количество мутаций на потомка
#define P_SUB 0.7         // вероятность, что мутация — это замена (иначе — пропуск)
#define LAMBDA_GAP 0.7    // параметр лямбда для экспоненциального распределения длины пропуска
#define MAX_GAP 6         // максимальная длина пропуска
#define MAX_LEN 50        // фиксированная длина


typedef struct Node {
	int id;
	int depth;
	char* seq;
	struct Node** children;
} Node;


static double urand(void) { return (double)rand() / ((double)RAND_MAX + 1.0); }
static char random_base(void) { return ALPHABET[rand() % ALPH_SIZE]; }

// экспоненциальное распределение (целое >= 1)
static int sample_exp_len(double lambda, int maxv) {
	double u = urand();
	if (u <= 1e-12) u = 1e-12;
	double x = -log(u) / lambda;
	int k = (int)(x)+1;
	if (k < 1) k = 1;
	if (k > maxv) k = maxv;
	return k;
}

// создать случайную последовательность
static char* random_sequence(void) {
	char* s = malloc(REF_LEN + 1);
	for (int i = 0; i < REF_LEN; i++) s[i] = random_base();
	s[REF_LEN] = '\0';
	return s;
}

// одно событие мутации либо замена, либо вставка пропуска
static void apply_mutation(char* seq) {
	int len = strlen(seq);
	int pos = rand() % len;
	double r = urand();

	if (r < P_SUB) {
		//замена
		char newb;
		do { newb = random_base(); } while (newb == seq[pos]);
		seq[pos] = newb;
	}
	else {
		int gap_len = sample_exp_len(LAMBDA_GAP, MAX_GAP);
		if (gap_len > len) gap_len = len;

		// создаём временную копию
		char tmp[MAX_LEN + 1];
		strcpy(tmp, seq);

		// вставляем пропуск на место pos (сдвигаем вправо)
		for (int i = 0; i < gap_len && pos + i < len; i++)
			seq[pos + i] = '-';

		// чтобы длина осталась прежней — обрезаем справа
		for (int i = pos + gap_len; i < len; i++)
			seq[i] = tmp[i];
	}
}

static char* mutate_sequence(const char* parent_seq) {
	char* child = malloc(MAX_LEN + 1);
	strcpy(child, parent_seq);

	for (int m = 0; m < N_MUT; m++) {
		apply_mutation(child);
	}

	return child;
}


static Node* create_node(int id, int depth, const char* seq) {
	Node* n = malloc(sizeof(Node));
	n->id = id;
	n->depth = depth;
	n->children = NULL;
	n->seq = malloc(strlen(seq) + 1);
	strcpy(n->seq, seq);
	return n;
}

static void free_node(Node* n) {
	if (!n) return;
	if (n->children) {
		for (int i = 0; i < BRANCHING; i++)
			free_node(n->children[i]);
		free(n->children);
	}
	free(n->seq);
	free(n);
}

static void build_tree(Node* root, int* next_id) {
	if (root->depth >= DEPTH) return;
	root->children = malloc(BRANCHING * sizeof(Node*));
	for (int i = 0; i < BRANCHING; i++) {
		char* child_seq = mutate_sequence(root->seq);
		Node* child = create_node((*next_id)++, root->depth + 1, child_seq);
		free(child_seq);
		root->children[i] = child;
		build_tree(child, next_id);
	}
}

static void print_tree(Node* root) {
	if (!root) return;  // проверка на NULL
	printf("ID=%03d depth=%d seq=%s\n", root->id, root->depth, root->seq);

	if (root->children) {
		for (int i = 0; i < BRANCHING; i++) {
			if (root->children[i])  // безопасная проверка
				print_tree(root->children[i]);
		}
	}
}

int main(void) {
	srand(time(NULL));

	char* root_seq = random_sequence();
	printf(" Original sequence (length %d):\n%s\n\n", REF_LEN, root_seq);

	Node* root = create_node(1, 0, root_seq);
	int next_id = 2;
	build_tree(root, &next_id);

	printf("Tree (length = %d):\n", REF_LEN);
	print_tree(root);
	printf("\n Nodes total: %d\n", next_id - 1);

	free(root_seq);
	free_node(root);
	printf("\n Press Enter");
	getchar();
	return 0;
}